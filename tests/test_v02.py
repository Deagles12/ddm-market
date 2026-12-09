"""Host-side contract checks and executable reference-model tests, not DayZ runtime tests."""
import unittest,json,sys,copy
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from check_config import validate
S=(ROOT/'DDM_Market/scripts/4_World/DDMServer.c').read_text()
P=(ROOT/'DDM_Market/scripts/4_World/DDMPlayer.c').read_text()
C=json.loads((ROOT/'examples/Config.json').read_text())
def page(rows,query,n):
    rows=[r for r in rows if query.lower() in r.lower()]; n=min(n,max(0,(len(rows)-1)//32));return n,len(rows),rows[n*32:n*32+32]
class V02(unittest.TestCase):
    def test_example(self): self.assertEqual(validate(C),[])
    def test_legacy_config(self):
        c=copy.deepcopy(C);c['Version']=1;c.pop('Zones');self.assertEqual(validate(c),[])
    def test_duplicates(self):
        c=copy.deepcopy(C);c['Products'].append(c['Products'][0]);self.assertTrue(validate(c))
    def test_invalid_stock(self):
        c=copy.deepcopy(C);c['Products'][0]['InitialStock']=99999;self.assertTrue(validate(c))
    def test_zone_required(self):
        c=copy.deepcopy(C);c['Enabled']=True;self.assertTrue(validate(c));c['Zones']=[dict(Name='Test',Position=[100,5,100],Radius=8)];self.assertEqual(validate(c),[])
    def test_pagination_boundaries(self):
        rows=[f'item {i}' for i in range(2048)];self.assertEqual(page(rows,'',63),(63,2048,rows[-32:]));self.assertEqual(page(rows,'',999),(63,2048,rows[-32:]));self.assertEqual(page(rows,'none',3),(0,0,[]))
    def test_filter(self): self.assertEqual(page(['Compass Navigation','Knife Tools'],'navigation',0),(0,1,['Compass Navigation']))
    def test_protocol_contract(self):
        self.assertIn('rpc.Write(page); rpc.Write(total); rpc.Write(balance); rpc.Write(status);',S);self.assertIn('ctx.Read(snap.Page)',P);self.assertIn('ctx.Read(snap.Total)',P);self.assertIn('ctx.Read(row.Category)',P);self.assertIn('DDMQuotedClasses.Find(cls)',S)
    def test_journal_order(self):
        begin = S.split('protected bool BeginEntry(', 1)[1].split('protected bool Begin(', 1)[0]
        finish = S.split('protected bool Finish(', 1)[1].split('protected bool Cancel(', 1)[0]
        init = S.split('void Init()', 1)[1].split('// Main market RPC handler', 1)[0]
        self.assertLess(begin.index('SaveJournal(entry)'), begin.index('MarkHotDirty()'))
        self.assertLess(finish.index('if (!ForceFlushHot())'), finish.index('ClearJournal()'))
        self.assertIn('FileExist(JOURNAL) || FileExist(JOURNAL_STAGE)', init)
    def test_legacy_backup_guard(self):
        loader = S.split('protected bool LoadLedger()', 1)[1].split('protected bool HasSplitLedgerEvidence()', 1)[0]
        self.assertLess(loader.index('HasSplitLedgerEvidence()'), loader.index('FileExist(STATE)'))
        self.assertIn('FileExist(BACKUP) || FileExist(STATE_STAGE)', loader)

if __name__=='__main__': unittest.main(verbosity=2)
