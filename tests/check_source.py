"""Host-only structural checks and pricing property tests; not an Enforce compiler."""
from pathlib import Path
import json, re, unittest, xml.etree.ElementTree as ET
ROOT=Path(__file__).resolve().parents[1]
MOD=ROOT/'DDM_Market'
class Checks(unittest.TestCase):
    def test_config(self):
        c=json.loads((ROOT/'examples/Config.json').read_text())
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
        cfg=(MOD/'config.cpp').read_text()
        for layer in ('3_Game','4_World','5_Mission'):
            self.assertIn('DDM_Market/scripts/'+layer,cfg); self.assertTrue(any((MOD/'scripts'/layer).glob('*.c')))
        layout=(MOD/'gui/market.layout').read_text(); menu=(MOD/'scripts/5_Mission/DDMMenu.c').read_text()
        for name in re.findall(r'FindAnyWidget\("(.*?)"\)',menu): self.assertRegex(layout,r'WidgetClass '+name+r'\s*\{')
    def test_braces(self):
        for p in MOD.rglob('*'):
            if p.suffix not in ('.c','.cpp','.layout'): continue
            source=re.sub(r'"(?:\\.|[^"\\])*"|//[^\n]*','',p.read_text())
            n=0
            for ch in source:
                if ch=='{': n+=1
                if ch=='}': n-=1
                self.assertGreaterEqual(n,0,str(p))
            self.assertEqual(n,0,str(p))
if __name__=='__main__': unittest.main(verbosity=2)
