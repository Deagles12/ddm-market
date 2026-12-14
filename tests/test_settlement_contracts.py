from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1] / "DDM_Market/scripts"
SERVER = (ROOT / "4_World/DDMServer.c").read_text(encoding="utf8")



class SettlementContracts(unittest.TestCase):
    def test_single_writer(self):
        begin = SERVER.split("protected bool BeginEntry(")[1].split("protected bool Begin(")[0]
        self.assertIn("HasAnyPendingTrade()", begin)
        self.assertIn("FileExist(JOURNAL_STAGE)", begin)
        self.assertNotIn("RecoverPendingTrades()", SERVER)

    def test_flush_callback_releases_flag_even_after_direct_save(self):
        flush = SERVER.split("protected bool FlushWrites()")[1]
        self.assertLess(flush.index("m_FlushScheduled = false"), flush.index("if (!m_DirtyHot"))

    def test_unique_bulk_plan_before_journal(self):
        plan = SERVER.split("protected void StartBulkSale(")[1].split("BeginEntry(")[0]
        self.assertIn("selected.Find(", plan)
        self.assertIn("DDMProtocol.MAX_MONEY", plan)

    def test_expired_keys_are_pruned_without_evicting_live_requests(self):
        self.assertIn("m_IdempotencyKeys.Remove(", SERVER)
        self.assertIn("prior.Expires <= now", SERVER)

    def test_only_verified_journal_can_advance(self):
        save = SERVER.split("protected bool SaveJournal(")[1].split("protected bool FlushWrites(")[0]
        self.assertNotIn("DeleteFile(JOURNAL)", save)
        promoted = save.split("CopyFile(JOURNAL_STAGE, JOURNAL)")[1]
        for check in ("LoadFile(JOURNAL, promoted", "promoted.Entry != entry", "promoted.Revision != journal.Revision"):
            self.assertLess(promoted.index(check), promoted.index("DeleteFile(JOURNAL_STAGE)"))

    def test_wallet_room_consumed_by_each_line_before_deletion(self):
        start = SERVER.split("protected void StartBulkSale(")[1].split("BeginEntry(")[0]
        self.assertLess(start.index("prices[saleIndex] > walletRoom"), start.index("walletRoom -= prices[saleIndex]"))

    def test_finalize_requires_matching_owner_revision_and_journal(self):
        for op in ("Finish", "Cancel"):
            body = SERVER.split("protected bool " + op + "(")[1].split("ClearPendingTrade(")[0]
            self.assertIn("PendingMatches(", body)
        checks = SERVER.split("protected bool PendingMatches(")[1].split("protected bool Finish(")[0]
        for check in ("trade.PlayerId == playerId", "m_State.Pending == playerId", "trade.Revision == m_State.Revision", "FileExist(JOURNAL)"):
            self.assertIn(check, checks)

    def test_checked_addition_and_no_partial_background_flush(self):
        cart = SERVER.split("protected void BuyCart(")[1].split("BeginEntry(")[0]
        self.assertLess(cart.index("price > a.Balance - total"), cart.index("total += price"))
        bulk = SERVER.split("protected void SellBulk(")[1].split("StartBulkSale(")[0]
        self.assertLess(bulk.index("price > DDMProtocol.MAX_MONEY - account.Balance - total"), bulk.index("total += price"))
        flush = SERVER.split("protected bool FlushWrites()")[1].split("protected void ScheduleFlush()")[0]
        self.assertLess(flush.index("HasAnyPendingTrade()"), flush.index("SaveHot()"))

    def test_failed_flush_stops_before_cold_and_never_retries_when_locked(self):
        flush, schedule = SERVER.split("protected bool FlushWrites()")[1].split("protected void ScheduleFlush()")
        self.assertLess(flush.index("if (!m_Ready"), flush.index("SaveHot()"))
        self.assertIn("if (success && m_Ready && m_DirtyCold && !SaveCold())", flush)
        self.assertNotIn("ScheduleFlush();", flush)
        self.assertIn("m_Metrics.FailedWrites++", flush)
        self.assertLess(schedule.index("if (!m_Ready"), schedule.index("CallLater(FlushWrites"))

    def test_startup_rejects_orphan_pending_before_publication(self):
        load = SERVER.split("protected bool LoadLedger()")[1].split("protected bool HasSplitLedgerEvidence()")[0]
        self.assertLess(load.index('legacy.Pending != ""'), load.index("EnsureSplitLedgerMarker()"))
        active = SERVER.split("protected bool LoadActiveSplitLedger()")[1].split("protected bool VerifyLedgerHot(")[0]
        self.assertLess(active.index('hot.Pending != ""'), active.index("m_StateHot = hot"))

    def test_stage_checks_rows_and_matching_owner_before_promotion(self):
        save = SERVER.split("protected bool SaveHot()")[1].split("protected bool SaveCold()")[0]
        self.assertIn("DDMReadLedgerHot verify", save)
        for check in ("VerifyLedgerHot(verify)", "verify.Pending != m_StateHot.Pending"):
            self.assertLess(save.index(check), save.index("PromoteStaged("))

    def test_shared_hot_validation_uses_catalog_not_unbuilt_indexes(self):
        body = SERVER.split("protected bool VerifyLedgerHot(")[1].split("protected bool VerifyLedgerCold(")[0]
        self.assertNotIn("ledger.Pending", body)
        self.assertNotIn("m_Products.", body)
        for check in ("!account", 'account.Id == ""', "account.Balance < 0", "account.Balance > DDMProtocol.MAX_MONEY",
                      "accountIds.Contains(account.Id)", "!stock", "stock.ZoneIndex < 0", "stock.ZoneIndex >= m_LedgerZoneCount",
                      "stock.Count < 0", "stock.Count > capacity", "capacities.Contains(stock.ClassName)",
                      "stockKeys.Contains(stockKey)", "CapacityOverride"):
            self.assertIn(check, body)
        self.assertNotIn("stock.Count <= 0", body)
        self.assertNotIn("account.Balance <= 0", body)

    def test_ledger_zone_count_precedes_runtime_trader_registration(self):
        init = SERVER.split("void Init()")[1].split("m_Ready = true")[0]
        self.assertLess(init.index("m_LedgerZoneCount ="), init.index("LoadLedger()"))
        self.assertLess(init.index("LoadLedger()"), init.index("EditorLoadTraders()"))
        add = SERVER.split('BeginEntry("EDITOR CATALOG ADD ')[1].split('Finish("EDITOR")')[0]
        self.assertIn("int numZones = m_LedgerZoneCount;", add)
        self.assertLess(add.index("zoneIndex < numZones"), add.index("m_State.ZoneStocks.Insert"))
