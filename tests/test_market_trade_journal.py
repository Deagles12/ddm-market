from pathlib import Path
import re
import unittest
S=(Path(__file__).resolve().parents[1]/"DDM_Market/scripts/4_World/DDMServer.c").read_text(encoding="utf-8")
def section(name, tail):
    return S.split(name,1)[1].split(tail,1)[0]

class ServerTradeJournal(unittest.TestCase):
    def test_all_mutations_use_authenticated_owner(self):
        self.assertNotRegex(S, r"\b(?:Finish|Cancel)\(\)")
        self.assertIn("BeginEntry(entry, a.Id)", S)
        self.assertIn("BeginEntry(entryText, account.Id)", S)
        self.assertIn("Finish(m_SaleAccount.Id)", S)
        self.assertIn("Finish(m_BulkAccount.Id)", S)
    def test_keep_journal_on_failed_flush_or_reboot(self):
        for method, tail in (("protected bool Finish(", "protected bool Cancel("), ("protected bool Cancel(", "protected void IncrementZoneStock")):
            body=section(method,tail)
            self.assertLess(body.index("if (!ForceFlushHot())"), body.index("ClearJournal()"))
        init=section("void Init()", "// Main market RPC handler")
        self.assertRegex(init, r"FileExist\(JOURNAL\)\s*\|\|\s*FileExist\(JOURNAL_STAGE\)")
        self.assertNotIn("RecoverPendingTrades()",init)
    def test_new_account_is_saved_before_exposing_it(self):
        fn=section("protected DDMAccount Account(", "protected int ResolveZone")
        self.assertLess(fn.index("if (!SaveHot())"),fn.index("m_Accounts.Insert"))
        self.assertIn("m_Config.StartingBalance",fn)
    def test_cart_never_charges_above_confirmed_estimate(self):
        cart = section("protected void BuyCart(", "protected void BuyBundle(")
        check = "if (approvedTotal < total)"
        self.assertLess(cart.index(check), cart.index("BeginEntry(entry, a.Id)"))
        self.assertIn("BuyCart(player, a, zone, cart, cls.ToInt())", S)
        menu = (Path(__file__).resolve().parents[1] / "DDM_Market/scripts/5_Mission/DDMMenu.c").read_text(encoding="utf-8")
        self.assertIn("p.DDMRequest(op, token, approvedTotal.ToString(),", menu)
if __name__ == "__main__":
    unittest.main()
