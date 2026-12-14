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
