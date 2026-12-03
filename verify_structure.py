from pathlib import Path
import re

MOD = Path('DDM_Market')

config = (MOD / 'config.cpp').read_text()
mod = (Path('mod.cpp')).read_text()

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
for f in required:
    p = MOD / f
    print(('OK' if p.exists() else 'MISSING') + ': ' + f)

addons = Path('addons/DDM_Market')
if addons.exists():
    print('addons/DDM_Market/ exists')
    for f in required:
        p = addons / f
        print(('OK' if p.exists() else 'MISSING') + ': addons/DDM_Market/' + f)
else:
    print('addons/DDM_Market/ NOT FOUND')