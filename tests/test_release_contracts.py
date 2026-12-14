from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1] / "DDM_Market/scripts"
SERVER = (ROOT / "4_World/DDMServer.c").read_text(encoding="utf8")
MENU = (ROOT / "5_Mission/DDMMenu.c").read_text(encoding="utf8")


class ReleaseContracts(unittest.TestCase):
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

    def test_filter_uses_current_page_and_preview_handles_missing_inventory(self):
        self.assertNotIn("m_FullCatalog", MENU)
        self.assertIn("foreach (DDMRow row: m_Snapshot.Rows)", MENU.split("void ApplyLocalFilter()")[1])
        self.assertIn("!m_TryOnEntity.GetInventory()", MENU)

    def test_expired_keys_are_pruned_without_evicting_live_requests(self):
        self.assertIn("m_IdempotencyKeys.Remove(", SERVER)
        self.assertIn("prior.Expires <= now", SERVER)

    def test_action_palette(self):
        layout = (ROOT.parent / "gui/market.layout").read_text(encoding="utf8")
        for name, style in (("Buy", "color 0.35 1 0.55 1"), ("Sell", "color 1 0.35 0.35 1"), ("SellAll", "style DDMSellAll")):
            line = layout.split("ButtonWidgetClass " + name + " {")[1].splitlines()[0]
            self.assertIn(style, line)
