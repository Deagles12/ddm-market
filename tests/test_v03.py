"""Offline regression tests; not an Enforce compiler or runtime."""
import copy, json, sys, unittest, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from check_config import validate
from migrate_ledger import load_target_config, migrate
C=json.loads((ROOT/'examples/Config.specialists.json').read_text())
S=(ROOT/'DDM_Market/scripts/4_World/DDMServer.c').read_text()
P=(ROOT/'DDM_Market/scripts/4_World/DDMPlayer.c').read_text()
U=(ROOT/'DDM_Market/scripts/5_Mission/DDMMenu.c').read_text()
def ledger(): return {'Version':1,'Revision':10,'Pending':'','Accounts':[{'Id':'abc','Balance':542}], 'Stocks':[{'ClassName':p['ClassName'],'Count':p['InitialStock']} for p in C['Products']]}
class V03(unittest.TestCase):
    def test_specialists(self): self.assertEqual(validate(C),[])
    def test_unknown_category(self):
        c=copy.deepcopy(C);c['Zones'][0]['Categories']=['typo'];self.assertTrue(validate(c))
    def test_duplicate_trader(self):
        c=copy.deepcopy(C);c['Zones'][1]['Name']=c['Zones'][0]['Name'].upper();self.assertTrue(validate(c))
    def test_permissions(self):
        c=copy.deepcopy(C);c['Zones'][0].update(AllowBuy=False,AllowSell=False);self.assertTrue(validate(c))
    def test_zone_bound_quote(self):
        self.assertIn('player.DDMQuoteZone != zone',S);self.assertIn('player.DDMQuoteZone = zone;',S);self.assertIn('AllowsProduct(zone, p)',S);self.assertIn('AllowsProduct(zone, product)',S)
    def test_permissions_server_and_client(self):
        self.assertIn('!trader.AllowBuy',S);self.assertIn('!trader.AllowSell',S);self.assertIn('m_Snapshot.AllowBuy',U);self.assertIn('m_Snapshot.AllowSell',U)
    def test_snapshot_contract(self):
        self.assertIn('rpc.Write(traderName); rpc.Write(allowBuy); rpc.Write(allowSell);',S);self.assertIn('!ctx.Read(snap.Trader) || !ctx.Read(snap.AllowBuy) || !ctx.Read(snap.AllowSell)',P)
    def test_preview_lifecycle_contract(self):
        self.assertIn('ECE_LOCAL',U);self.assertIn('override void OnHide()',U);self.assertIn('ObjectDelete(m_PreviewEntity)',U);self.assertIn('m_Preview.SetItem(null)',U);self.assertIn('ShowPreview(r.ClassName)',U);self.assertNotIn('DayZGame.m_IsPreviewSpawn',U)
    def test_migration_preserves_balances(self):
        old=ledger(); before=copy.deepcopy(old);c=copy.deepcopy(C);c['Products'].append(dict(ClassName='NewItem',Label='New',Category='Tools',BaseBuy=25,InitialStock=2,Capacity=10));new,changes=migrate(c,old);self.assertEqual(old,before);self.assertEqual(new['Accounts'],old['Accounts']);self.assertEqual(new['Revision'],11)
        # New v4 format: ZoneStocks with one entry per zone
        num_zones = len(c['Zones'])
        new_item_stocks = [z for z in new['ZoneStocks'] if z['ClassName'] == 'NewItem']
        self.assertEqual(len(new_item_stocks), num_zones)
        # proportional: 2 items split across 2 zones = 1 each
        for zs in new_item_stocks:
            self.assertEqual(zs['Count'], 1)
    def test_migration_refuses_removal(self):
        c=copy.deepcopy(C);c['Products'].pop();self.assertRaises(ValueError,migrate,c,ledger())
        migrated = migrate(c,ledger(),True)[0]
        num_zones = len(c['Zones'])
        self.assertEqual(len(migrated['ZoneStocks']), 3 * num_zones)
    def test_migration_refuses_clamp(self):
        c=copy.deepcopy(C);c['Products'][0].update(Capacity=2,InitialStock=2);self.assertRaises(ValueError,migrate,c,ledger())
        migrated = migrate(c,ledger(),False,True)[0]
        num_zones = len(c['Zones'])
        first_cls = c['Products'][0]['ClassName']
        first_stocks = [z for z in migrated['ZoneStocks'] if z['ClassName'] == first_cls]
        self.assertEqual(len(first_stocks), num_zones)
        for zs in first_stocks:
            self.assertEqual(zs['Count'], 1)  # 2 split across 2 zones
    def test_migration_refuses_pending(self):
        old=ledger();old['Pending']='BUY';self.assertRaises(ValueError,migrate,C,old)
    def test_migration_refuses_duplicates(self):
        old=ledger();old['Accounts'].append(old['Accounts'][0]);self.assertRaises(ValueError,migrate,C,old)

    def test_migration_uses_editor_catalog(self):
        with tempfile.TemporaryDirectory() as directory:
            profile = Path(directory)
            config_path = profile / 'Config.json'
            ledger_path = profile / 'Ledger.json'
            config_path.write_text(json.dumps(C), encoding='utf-8')
            items_path = profile / 'Items.json'
            added = dict(ClassName='EditorItem', Label='New', Category='Tools',
                         BaseBuy=25, InitialStock=2, Capacity=10)
            items_path.write_text(json.dumps({'Products': C['Products'] + [added]}), encoding='utf-8')

            old = ledger()
            old['Stocks'].append({'ClassName': 'EditorItem', 'Count': 6})
            config = load_target_config(config_path, ledger_path)
            candidate, changes = migrate(config, old)
            num_zones = len(config['Zones'])
            editor_stocks = [z for z in candidate['ZoneStocks'] if z['ClassName'] == 'EditorItem']
            self.assertEqual(len(editor_stocks), num_zones)
            # proportional: 6 split across 2 zones = 3 each
            self.assertEqual(editor_stocks[0]['Count'], 3)
            self.assertEqual(editor_stocks[1]['Count'], 3)
            self.assertEqual(candidate['Accounts'], old['Accounts'])
            # Changes now include zone splits for all products; EditorItem zone assignments are in changes
            self.assertTrue(any('EditorItem' in c for c in changes))

            explicit = profile / 'Items.new.json'
            explicit.write_text(json.dumps({'Products': C['Products']}), encoding='utf-8')
            config = load_target_config(config_path, ledger_path, explicit)
            with self.assertRaisesRegex(ValueError, '--allow-remove'):
                migrate(config, old)

            items_path.rename(profile / 'Items.json.bak')
            with self.assertRaisesRegex(ValueError, 'backup exists'):
                load_target_config(config_path, ledger_path)
            items_path.write_text('{"Products": []}', encoding='utf-8')
            with self.assertRaisesRegex(ValueError, 'non-empty Products'):
                load_target_config(config_path, ledger_path)

if __name__=='__main__': unittest.main(verbosity=2)