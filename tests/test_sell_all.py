from pathlib import Path
from unittest import TestCase
S=(Path(__file__).resolve().parents[1]/"DDM_Market/scripts")
SERVER=(S/"4_World/DDMServer.c").read_text(encoding="utf-8")
PLAYER=(S/"4_World/DDMPlayer.c").read_text(encoding="utf-8")
DATA=(S/"3_Game/DDMData.c").read_text(encoding="utf-8")
def body(a,b): return SERVER.split(a,1)[1].split(b,1)[0]
class SellAllContracts(TestCase):
    def test_separate_op_and_bounded_quoted_unit_count(self):
        self.assertIn("SELL_ALL = 6;",DATA)
        self.assertIn("MAX_SELL_ALL = 100;",DATA)
        plan=body("protected void QuoteAllCargo(","protected void SellAllCargo(")
        for t in ("Math.Min(eligible, Math.Min(room, DDMProtocol.MAX_SELL_ALL))","stock + count + 1","DDMProtocol.MAX_MONEY - balance - total","total += price"):
            self.assertIn(t,plan)
    def test_no_selection_or_amount_from_client(self):
        trade=body("protected void SellAllCargo(","protected void StartBulkSale(")
        for t in ("IsProtected(cls)", "DDMQuotedClasses.Find(cls)", "EditorAllows(zone, cls, DDMProtocol.SELL)", "CollectTradeInventory", "item.GetType() != cls","!CanSellFromCargo(player, item)","stock + selected.Count() + 1","unitPrice > left"):
            self.assertIn(t,trade)
        self.assertLess(trade.index("DDMSaleTotals.Get(cls) != actualTotal"),trade.index("StartBulkSale("))
        self.assertIn("DDMSaleCounts.Get(cls) != selected.Count()",trade)
    def test_idempotent_journal_checked_before_delete_and_pay(self):
        route=body("if (op == DDMProtocol.SELL_ALL) {","if (op == DDMProtocol.SELL_BULK)")
        self.assertLess(route.index("MarkIdempotent(requestId)"),route.index("SellAllCargo("))
        start=body("protected void StartBulkSale(","protected void ConfirmBulkSale(")
        self.assertLess(start.index("BeginEntry("),start.index("DeleteSafe()"))
        confirm=body("protected void ConfirmBulkSale(","protected bool IsCargo(")
        self.assertLess(confirm.index("if (remaining)"),confirm.index("Balance += paid"))
        self.assertLess(confirm.index("Balance += paid"),confirm.index("Finish(m_BulkAccount.Id)"))
    def test_client_full_and_delta_receive_quantities_and_quote(self):
        for fld in ("SellAllCount","SellAllTotal"):
            for target in ("row","rowDelta"):
                self.assertIn(f"ctx.Read({target}.{fld})",PLAYER)
            self.assertIn(f"existing.{fld} = rowDelta2.{fld}",PLAYER)
        self.assertIn("rpc.Write(allCount); rpc.Write(allTotal)",SERVER)

    def test_inventory_snapshot_and_existing_bulk_sales_use_same_cargo_tree(self):
        tree=body("protected void CollectTradeInventory(", "protected bool CanSellFromCargo(")
        for symbol in ("GetItemInHands()", "GetAttachmentFromIndex", "GetCargo()", "cargo.GetItem(index)", "visited.Contains"):
            self.assertIn(symbol,tree)
        self.assertEqual(SERVER.count("CollectTradeInventory(player, entries);"),3)

class SellAllMenuContracts(TestCase):
    menu = (S / "5_Mission/DDMMenu.c").read_text(encoding="utf-8")
    render = menu.split("protected void RenderSellAll(", 1)[1].split("protected void ApplyDetail(", 1)[0]

    def test_action_and_estimate_use_server_quote(self):
        self.assertIn('"Owned: " + row.Owned.ToString()', self.render)
        self.assertIn('"Eligible: " + row.Sellable.ToString()', self.render)
        self.assertIn('m_SellAllLabel.SetText("Sell all  x" + row.SellAllCount.ToString()', self.render)
        self.assertIn('m_SellAllEstimate.SetText(row.SellAllTotal.ToString()', self.render)
        self.assertIn("m_SellAll.Enable(CanSellSelectedBatch(row))", self.render)

    def test_stock_full_precedes_zero_eligible_hint(self):
        self.assertIn("if (!itemSell || stock >= tradeCapacity) sellable = 0;", SERVER)
        self.assertLess(self.render.index("row.Stock >= row.TradeCapacity"),
                        self.render.index("row.Sellable < 1"))

    def test_partial_quote_must_reach_limit_before_naming_it(self):
        partial = self.render.split("if (row.SellAllCount < row.Sellable)", 1)[1]
        self.assertRegex(partial, r'if \(row.SellAllCount == row.TradeCapacity - row.Stock\)\s+m_SellAllHint.SetText\(eligible \+ " \| Stock limit"')
        self.assertRegex(partial, r'else if \(row.SellAllCount == DDMProtocol.MAX_SELL_ALL\)\s+m_SellAllHint.SetText\(eligible \+ " \| Batch limit"')
        self.assertIn('m_SellAllHint.SetText(eligible + " | Trade limit")', partial)
