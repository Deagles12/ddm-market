"""Static contracts for the shipped Enforce sources; not a DayZ runtime test."""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1] / "DDM_Market"
WORLD = ROOT / "scripts/4_World"
SERVER = (WORLD / "DDMServer.c").read_text(encoding="utf-8-sig")
PLAYER = (WORLD / "DDMPlayer.c").read_text(encoding="utf-8-sig")
MENU = (ROOT / "scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8-sig")


class InventoryContracts(unittest.TestCase):
    def ordered(self, source, *statements):
        cursor = 0
        for statement in statements:
            pos = source.find(statement, cursor)
            self.assertGreaterEqual(pos, 0, f"Missing or out of order: {statement}")
            cursor = pos + len(statement)

    def test_inventory_wire_order_matches_both_readers(self):
        fields = "ClassName Label Count Price Protected Equipped Sellable".split()
        self.assertEqual(re.findall(r"rpc\.Write\(inv\.(\w+)\)", SERVER), fields)
        for name in ("inv", "invRow"):
            with self.subTest(reader=name):
                self.assertEqual(re.findall(rf"ctx\.Read\({name}\.(\w+)\)", PLAYER), fields)
        self.ordered(SERVER, "rpc.Write(inventoryValue)", "rpc.Write(m_ReplyInventoryRows.Count())",
                     "rpc.Write(inv.ClassName)", "WriteOrders(rpc", "rpc.Write(count)")
        self.ordered(PLAYER, "ctx.Read(snap.InventoryValue)", "ctx.Read(inventoryCount)",
                     "ctx.Read(inv.ClassName)", "snap.Inventory.Insert(inv)", "ctx.Read(orderCount)",
                     "ctx.Read(rowCount)", "DDMClientSnapshot = snap")

    def test_catalog_page_contract_from_server_to_buttons(self):
        data = (ROOT / "scripts/3_Game/DDMData.c").read_text()
        layout = (ROOT / "gui/market.layout").read_text(encoding="utf-8-sig")
        self.assertRegex(data, r"MAX_ROWS\s*=\s*24;")
        slots = re.findall(r"ButtonWidgetClass\s+Card(\d+)\s*\{", layout)
        self.assertEqual(sorted(map(int, slots)), list(range(24)))
        self.ordered(SERVER, "(total - 1) / DDMProtocol.MAX_ROWS",
                     "total - page * DDMProtocol.MAX_ROWS", "count = DDMProtocol.MAX_ROWS",
                     "rpc.Write(count)", "page * DDMProtocol.MAX_ROWS + i")
        self.ordered(PLAYER, "rowCount > DDMProtocol.MAX_ROWS", "i < rowCount",
                     "ctx.Read(row.Owned)", "ctx.Read(row.Sellable)", "ctx.Read(row.SellAllCount)")
        self.ordered(MENU, "i < DDMProtocol.MAX_ROWS", 'FindAnyWidget("Card" + i.ToString())',
                     "m_Cards.Insert(card)", "(m_Page + 1) * DDMProtocol.MAX_ROWS < m_Snapshot.Total")

    def test_purchase_placement_before_debit_and_commit(self):
        buy = SERVER.split('Begin("BUY",', 1)[1].split("protected void Sell(", 1)[0]
        self.ordered(buy, "CreateInInventory(p.ClassName)", "if (!created)", "Cancel(a.Id)",
                     "return;", "created.GetHierarchyRootPlayer() != player", "return;",
                     "a.Balance -= price", "DecrementZoneStock(zone, p, 1)",
                     "ObserveTrade(p, a.Id, true)", "Finish(a.Id)", "Reply(player, a,")
        self.assertEqual(buy.count("a.Balance -="), 1)

    def test_confirmed_bulk_stock_and_payment_use_matching_indices(self):
        sale = SERVER.split("protected void StartBulkSale(", 1)[1].split("protected bool IsCargo(", 1)[0]
        self.ordered(sale, "m_BulkItems = selected", "m_BulkClasses = classes",
                     "m_BulkPrices = prices", "saleItem.DeleteSafe()", "CallLater(ConfirmBulkSale",
                     "foreach (ItemBase remaining: m_BulkItems)", "if (remaining)", "return;",
                     "i < m_BulkClasses.Count()", "FindProduct(m_BulkClasses[i])",
                     "IncrementZoneStock(m_BulkZone, saleProduct, 1)", "paid += m_BulkPrices[i]",
                     "m_BulkAccount.Balance += paid", "Finish(m_BulkAccount.Id)",
                     "if (committed) Reply(m_BulkPlayer, m_BulkAccount,")
        self.assertEqual(sale.count("m_BulkAccount.Balance +="), 1)


if __name__ == "__main__":
    unittest.main()
