from pathlib import Path
import re

MOD = Path(__file__).resolve().parent / 'DDM_Market'

config = (MOD / 'config.cpp').read_text(encoding='utf-8')
mod = (MOD.parent / 'mod.cpp').read_text(encoding='utf-8')

config_ver = re.search(r'version="([^"]+)"', config)
mod_ver = re.search(r'version = "([^"]+)"', mod)

print('config.cpp version:', config_ver.group(1) if config_ver else 'NOT FOUND')
print('mod.cpp version:', mod_ver.group(1) if mod_ver else 'NOT FOUND')

required = [
    'config.cpp', 'inputs.xml', '$PBOPREFIX$', 'stringtable.csv',
    'gui/market.layout', 'gui/editor.layout', 'gui/ddm_market.styles', 'gui/ddm_icons.imageset', 'gui/ddm_icons.edds',
    'scripts/3_Game/DDMData.c', 'scripts/3_Game/DDMEditorData.c',
    'scripts/4_World/DDMServer.c', 'scripts/4_World/DDMPlayer.c', 'scripts/4_World/DDMTerminal.c', 'scripts/4_World/DDMEditor.c', 'scripts/4_World/DDMEditorPlayer.c',
    'scripts/5_Mission/DDMMenu.c', 'scripts/5_Mission/DDMEditorMenu.c', 'scripts/5_Mission/DDMIcons.c',
]
required += [
    'gui/ddm_icons@2x.edds',
    'scripts/5_Mission/DDMCatalogGrid.c',
    'scripts/5_Mission/DDMMission.c',
]
missing = [name for name in required if not (MOD / name).is_file()]
if missing:
    raise SystemExit('Missing addon files: ' + ', '.join(missing))
if not config_ver or not mod_ver or config_ver.group(1) != mod_ver.group(1):
    raise SystemExit('Missing or inconsistent addon version')
if (MOD.parent / 'addons/DDM_Market').exists():
    raise SystemExit('Ambiguous source tree: build only DDM_Market/')
print(f'OK: {len(required)} required addon files')
