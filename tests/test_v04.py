"""Reference-model tests and static contracts, not execution of Enforce code."""
import copy, json, sys, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]; sys.path.insert(0,str(ROOT/'tools'))
from check_config import validate
M=ROOT/'DDM_Market'; S=(M/'scripts/4_World/DDMServer.c').read_text(); P=(M/'scripts/4_World/DDMPlayer.c').read_text(); U=(M/'scripts/5_Mission/DDMMenu.c').read_text(); D=(M/'scripts/3_Game/DDMData.c').read_text(); T=(M/'scripts/4_World/DDMTerminal.c').read_text()
C=json.loads((ROOT/'examples/Config.terminals.json').read_text())

def checkout(products, cart, quoted, allowed, balance, slots):
    """Model of preflight and ordered partial delivery; no disk/engine simulation."""
    if not 1<=len(cart)<=8: raise ValueError('size')
    remaining={k:v[0] for k,v in products.items()}; prices=[]
    for cls in cart:
        if cls not in quoted or cls not in allowed or cls not in products: raise ValueError('forbidden')
        stock,cap,base=products[cls]
        if remaining[cls]<=0: raise ValueError('stock')
        prices.append(base*(125-50*remaining[cls]//cap)//100); remaining[cls]-=1
    if sum(prices)>balance: raise ValueError('funds')
    actual={k:v[0] for k,v in products.items()}
    delivered=cart[:slots]
    for cls in delivered: actual[cls]-=1
    return actual,balance-sum(prices[:slots]),delivered

class V04(unittest.TestCase):
    def setUp(self): self.items={'A':(10,20,100),'B':(1,20,80)}; self.all={'A','B'}
    def run_cart(self,cart,balance=500,slots=8,quoted=None,allowed=None): return checkout(self.items,cart,self.all if quoted is None else quoted,self.all if allowed is None else allowed,balance,slots)
    def test_terminal_example(self): self.assertEqual(validate(C),[])
    def test_terminal_toggle(self):
        c=copy.deepcopy(C);c['Zones'][0]['UseTerminal']='true';self.assertTrue(validate(c))
    def test_terminal_orientation(self):
        c=copy.deepcopy(C);c['Zones'][0]['Orientation']=[0,0,999];self.assertTrue(validate(c))
    def test_price_of_repeated_item(self): self.assertEqual(self.run_cart(['A','A']),({'A':8,'B':1},297,['A','A']))
    def test_partial_delivery(self): self.assertEqual(self.run_cart(['A','B','A'],slots=1),({'A':9,'B':1},400,['A']))
    def test_no_space(self): self.assertEqual(self.run_cart(['A','B'],slots=0),({'A':10,'B':1},500,[]))
    def test_no_stock(self): self.assertRaises(ValueError,self.run_cart,['B','B'])
    def test_no_money(self): self.assertRaises(ValueError,self.run_cart,['A','A'],balance=202)
    def test_unquoted(self): self.assertRaises(ValueError,self.run_cart,['A','B'],quoted={'A'})
    def test_forbidden(self): self.assertRaises(ValueError,self.run_cart,['B'],allowed={'A'})
    def test_size_bounds(self):
        for n in (0,9): self.assertRaises(ValueError,self.run_cart,['A']*n)
        self.assertEqual(len(self.run_cart(['A']*8,balance=2000)[2]),8)
    def test_preflight_before_mutation(self):
        b=S.split('protected void BuyCart(')[1].split('protected void Buy(')[0]
        self.assertLess(b.index('a.Balance < total'),b.index('BeginEntry(entry)')); self.assertLess(b.index('BeginEntry(entry)'),b.index('CreateInInventory')); self.assertLess(b.index('GetHierarchyRootPlayer()'),b.index('a.Balance -= prices[i]')); self.assertLess(b.index('a.Balance -= prices[i]'),b.index('Finish()'))
    def test_checkout_token_consumed(self): self.assertIn('player.DDMQuoteToken = 0; BuyCart',S)
    def test_rpc_bounded_cart_and_price(self):
        self.assertIn('count > DDMProtocol.MAX_CART',P);self.assertIn('rpc.Write(p.BaseBuy)',S);self.assertIn('ctx.Read(row.BaseBuy)',P);self.assertIn('DDMPrice.At(row.BaseBuy',U);self.assertIn('EditorBuyPrice(zone, p, p.Stock - count)',S)
    def test_terminal_guard(self):
        self.assertIn('ECE_NOPERSISTENCY_WORLD',S);self.assertIn('if (!terminal) continue;',S);self.assertIn('terminal.GetPosition()',S);self.assertIn('RegisterActions(TTypenameArray actions)',T);self.assertIn('AddAction(DDMActionTrade',P)
    def test_no_client_autoretry(self): self.assertIn('m_Cart.Clear();',U);self.assertIn('No reply. Press Refresh.',U)
if __name__=='__main__': unittest.main(verbosity=2)
