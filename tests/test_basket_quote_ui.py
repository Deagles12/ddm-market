"""Contract tests for the retail basket's two price capacities and counted payload."""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "DDM_Market/scripts"
MENU = (ROOT / "5_Mission/DDMMenu.c").read_text(encoding="utf-8")
PLAYER = (ROOT / "4_World/DDMPlayer.c").read_text(encoding="utf-8")
SERVER = (ROOT / "4_World/DDMServer.c").read_text(encoding="utf-8")

class BasketQuote(unittest.TestCase):
    def test_server_exposes_pricing_capacity_separately_from_trader_limit(self):
        self.assertIn("rpc.Write(stock); rpc.Write(p.Capacity); rpc.Write(p.BaseBuy)", SERVER)
        self.assertIn("int tradeCapacity = EditorCapacity(zone, p);", SERVER)
        self.assertIn("rpc.Write(tradeCapacity)", SERVER)
        self.assertIn("p.Pricing && p.Stats && p.Stats.Price > 0", SERVER)
        self.assertIn("if (i == 0 || row.StableBuy) total += row.Buy;", MENU)

    def test_counted_entries_keep_an_owner_through_server_dispatch(self):
        for token in ("ref array<string> Entries", "if (!ctx.Read(wireCount)) return;",
                      "while (itemIndex < wireCount)", "decodedEntries.Insert(decodedClass)",
                      "payload.Entries = decodedEntries;",
                      "if (payload.Entries.Count() != wireCount) return;",
                      "Handle(this, sender, payload, op, token"):
            self.assertIn(token, PLAYER)
        self.assertIn("array<string> cart = payload.Entries;", SERVER)
        self.assertIn("basketCount < 1 || basketCount > DDMProtocol.MAX_CART", SERVER)
        self.assertIn("if (approvedTotal < total)", SERVER)

    def test_stepper_clamps_to_quote_stock_and_cart_protocol_cap(self):
        for part in ('FindAnyWidget("CartQuantity")', "m_QtyClass != row.ClassName",
                     "Math.Clamp(row.Stock, 1, DDMProtocol.MAX_CART)", "qty < QtyLimit(row)",
                     "CartCount(r.ClassName) + purchaseQty <= r.Stock"):
            self.assertIn(part, MENU)

    def test_buy_now_batch_is_separate_from_saved_basket(self):
        for part in ("immediate.Insert(r.ClassName)", "Send(DDMProtocol.CART, cost.ToString(), immediate)",
                     "m_CheckoutPending = overrideCart == null", "purchase = overrideCart",
                     "Send(DDMProtocol.BUY, r.ClassName)"):
            self.assertIn(part, MENU)

    def test_removal_uses_clicked_group_not_selected_product(self):
        self.assertIn("m_BasketButtons.Find(hitLine)", MENU)
        self.assertIn("m_Cart.Find(m_BasketClasses[basketLine])", MENU)
        self.assertIn("chip.Show(show)", MENU)

    def test_bundle_prices_use_trader_snapshot_and_missing_parts_fail_closed(self):
        helper = MENU.split("protected int CalculateBundlePrice", 1)[1].split("// Wheel", 1)[0]
        self.assertIn("total += part.Buy", helper)
        self.assertIn("!part.CanBuy || part.Stock < 1", helper)
        self.assertIn("return -1", helper)
        self.assertNotIn("DDMPrice.At", helper)
        self.assertIn("PurchaseTotal(r) > 0", MENU)

    def test_bundle_ceiling_is_on_wire_and_checked_before_storage_or_spawn(self):
        self.assertIn("if (op == DDMProtocol.BUY_BUNDLE) rpc.Write(approvedBundle)", PLAYER)
        self.assertIn("!ctx.Read(payload.BundleCeiling)", PLAYER)
        self.assertIn("bundleAttachments, payload.BundleCeiling", SERVER)
        body = SERVER.split("protected void BuyBundle(", 1)[1].split("protected void Buy(", 1)[0]
        ceiling = body.index("totalPrice > approvedTotal")
        self.assertLess(ceiling, body.index('Begin("BUY_BUNDLE"'))
        self.assertLess(ceiling, body.index("CreateInInventory"))
        self.assertIn("player.DDMQuotedClasses.Find(attClass) == -1", body)

    def test_stale_basket_keeps_last_price_but_cannot_checkout(self):
        calc = MENU.split("protected int LineTotal", 1)[1].split("protected int CartTotal", 1)[0]
        self.assertNotIn("m_Snapshot", calc)
        self.assertIn('priceLabel += " (last quote)"', MENU)
        self.assertIn("Refresh prices before checkout.", MENU)
        self.assertIn("bool currentBasket = active && CartOnCurrentQuote()", MENU)
        self.assertIn("m_CartCheckout.Enable(currentBasket", MENU)

if __name__ == "__main__":
    unittest.main()
