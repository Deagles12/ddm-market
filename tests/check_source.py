"""Host-only structural checks and pricing property tests; not an Enforce compiler."""
from pathlib import Path
import json, re, unittest, xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
MOD=ROOT/'DDM_Market'
class Checks(unittest.TestCase):
    def test_config(self):
        c=json.loads((ROOT/'examples/Config.json').read_text(encoding='utf-8'))
        self.assertFalse(c['Enabled']); self.assertEqual(len({p['ClassName'] for p in c['Products']}),len(c['Products']))
        for p in c['Products']:
            self.assertTrue(0<=p['InitialStock']<=p['Capacity'])
    def test_price_properties(self):
        for base in (10,80,120,220,100000):
            for cap in (1,15,20,100,10000):
                buy=lambda s: base*(125-50*s//cap)//100
                sell=lambda s: buy(min(cap,s+1))*60//100
                for stock in range(cap+1):
                    self.assertGreater(buy(stock),0)
                    self.assertLess(sell(stock),buy(stock))
                    if stock: self.assertLess(sell(stock-1),buy(stock))
    def test_input(self):
        tree=ET.parse(MOD/'inputs.xml'); self.assertEqual(tree.find('.//actions/input').attrib['name'],'UADDMOpenMarket')
    def test_layers_and_layout(self):
        cfg=(MOD/'config.cpp').read_text(encoding='utf-8')
        for layer in ('3_Game','4_World','5_Mission'):
            self.assertIn('DDM_Market/scripts/'+layer,cfg); self.assertTrue(any((MOD/'scripts'/layer).glob('*.c')))
        layout=(MOD/'gui/market.layout').read_text(encoding='utf-8'); menu=(MOD/'scripts/5_Mission/DDMMenu.c').read_text(encoding='utf-8')
        for name in re.findall(r'FindAnyWidget\("(.*?)"\)',menu): self.assertRegex(layout,r'WidgetClass '+name+r'\s*\{')
    def test_optional_market_mechanics_are_server_authoritative(self):
        data=(MOD/'scripts/3_Game/DDMData.c').read_text(encoding='utf-8')
        server=(MOD/'scripts/4_World/DDMServer.c').read_text(encoding='utf-8')
        player=(MOD/'scripts/4_World/DDMPlayer.c').read_text(encoding='utf-8')
        for flag in ('SmartInventory','CommunityOrders','MarketIntelligence'):
            self.assertIn(flag,data); self.assertIn(flag,server)
        self.assertIn('ContributeOrder',server); self.assertIn('RecordHistory',server)
        self.assertIn('SELL_BULK',server); self.assertIn('MAX_INVENTORY_ROWS',server)
    def test_market_history_snapshot_order(self):
        server=(MOD/'scripts/4_World/DDMServer.c').read_text(encoding='utf-8')
        client=(MOD/'scripts/4_World/DDMPlayer.c').read_text(encoding='utf-8')
        # New delta snapshot format - check for history fields in row delta
        self.assertIn('rpc.Write(rowDelta.Buy)', server)
        self.assertIn('rpc.Write(rowDelta.Sell)', server)
        self.assertIn('rpc.Write(rowDelta.Stock)', server)
        self.assertIn('rpc.Write(rowDelta.Demand)', server)
        self.assertIn('rpc.Write(rowDelta.Trend)', server)
        self.assertIn('rpc.Write(rowDelta.Owned)', server)
        self.assertIn('rpc.Write(rowDelta.Sellable)', server)
        self.assertIn('rpc.Write(rowDelta.CanBuy)', server)
        self.assertIn('rpc.Write(rowDelta.CanSell)', server)
        self.assertIn('rpc.Write(rowDelta.TradeCapacity)', server)
        self.assertIn('rpc.Write(rowDelta.RequestedByOrder)', server)
        self.assertLess(client.index('ctx.Read(rowDelta.Buy)'), client.index('ctx.Read(rowDelta.Trend)'))
        self.assertIn('historyCount > DDMProtocol.MAX_HISTORY', client)
        self.assertIn('product.PriceHistory.RemoveOrdered(0)', server)
    def test_favorites_are_separate_from_loot_selection(self):
        menu=(MOD/'scripts/5_Mission/DDMMenu.c').read_text(encoding='utf-8')
        self.assertIn('LoadFile(FAVORITES_FILE, m_Favorites',menu)
        self.assertIn('SaveFile(FAVORITES_FILE, m_Favorites',menu)
        self.assertIn('DDMProtocol.SELL_BULK, "", m_Loot',menu)
    def test_action_declared_before_player_use(self):
        player=(MOD/'scripts/4_World/DDMPlayer.c').read_text(encoding='utf-8')
        terminal=(MOD/'scripts/4_World/DDMTerminal.c').read_text(encoding='utf-8')
        self.assertLess(player.index('class DDMActionTrade'),player.index('modded class PlayerBase'))
        self.assertLess(player.index('class DDMActionTrade'),player.index('AddAction(DDMActionTrade'))
        self.assertNotIn('class DDMActionTrade',terminal)
        self.assertIn('actions.Insert(DDMActionTrade)',terminal)
    def test_braces(self):
        for p in MOD.rglob('*'):
            if p.suffix not in ('.c','.cpp','.layout'): continue
            source=re.sub(r'"(?:\\.|[^"\\])*"|//[^\n]*','',p.read_text(encoding='utf-8'))
            n=0
            for ch in source:
                if ch=='{': n+=1
                if ch=='}': n-=1
                self.assertGreaterEqual(n,0,str(p))
            self.assertEqual(n,0,str(p))
if __name__=='__main__': unittest.main(verbosity=2)
