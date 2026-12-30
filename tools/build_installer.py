"""Package the built plugin for a mod manager."""
import argparse
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo


PACKAGE_FILES = (
    'VillageFactory.esp',
    'SKSE/Plugins/VillageFactory.dll',
)

MODULE = r"""<?xml version="1.0" encoding="UTF-8"?>
<config xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance"
        xsi:noNamespaceSchemaLocation="http://qconsulting.ca/fo3/ModConfig5.0.xsd">
  <moduleName>Village Factory</moduleName>
  <requiredInstallFiles>
    <file source="VillageFactory.esp" destination="VillageFactory.esp" />
    <file source="SKSE\Plugins\VillageFactory.dll" destination="SKSE\Plugins\VillageFactory.dll" />
  </requiredInstallFiles>
</config>
"""

INFO = """<?xml version="1.0" encoding="UTF-8"?>
<fomod>
  <Name>Village Factory</Name>
  <Version>1.0.0</Version>
  <Description>Birchwater Vale settlement and production for Skyrim SE.</Description>
</fomod>
"""

README = """Village Factory 1.0.0

Install this ZIP as a mod archive. Enable VillageFactory.esp and check that
the native plugin is under SKSE/Plugins in the mod's installed files.

Requires the Steam Windows x64 runtime 1.7.104.0, SKSE64 2.3.1 and the
matching versionlib-1-7-104-0.bin from Address Library v5.
Keep the Microsoft Visual C++ x64 Redistributable installed.
Load VillageFactory.esp after its masters Skyrim.esm and HearthFires.esm.
SKSE and Address Library supply runtime files and have no ESP slot.
The installer does not include official game files, SKSE or Address Library.

Press F6 to travel directly to Birchwater Vale or return. It needs no deed,
discovery or gold. If a menu is open, close it to continue the request.
Without a saved return point, the return destination is Riverwood.
Press F7 or activate the Birchwater Notice Board (E) for the Thane board.
Activate Universal Storage (E) at the center hub to deposit/withdraw resources.
Press B (or select Workshop Build on the board) to enter Real-Time 3D Workshop Mode:
  - Aim your camera to position the live 3D ghost preview + box pattern (Green = valid, Red = blocked).
  - Press 1-5 or Left/Right to switch categories (Housing, Farming, Production, Market, Civic).
  - Press Up/Down or [ / ] to cycle blueprints inside the category.
  - Press Q/E to rotate (90 deg in Grid-Snap, 15 deg smooth in Free Build).
  - Press G to toggle Grid-Snap vs Free Building; M for Wood/Stone; I for Instant vs Staged.
  - Press Enter or Space to Place Blueprint; Esc or B to exit Workshop Mode.
At a private residence, select it as your home to manage guest beds.
Look at an active vanilla follower when opening F7 to reserve a bed.
Invite to bed guides a dismissed guest already in the Vale.

Keep a matching backup of your save and SKSE co-save. For the first
playthrough use a new test save. Report problems with VillageFactory.log
and skse64.log in Documents/My Games/Skyrim Special Edition/SKSE.

Release build and offline tests passed. Camera behavior, NPC pathing and
save/load still require in-game verification.
"""


def build(package: Path, output: Path):
    contents = {name: (package / name).read_bytes() for name in PACKAGE_FILES}
    if not contents['VillageFactory.esp'].startswith(b'TES4') or not contents[PACKAGE_FILES[1]].startswith(b'MZ'):
        raise ValueError('Expected a compiled ESP and DLL in the package')
    contents.update({'fomod/ModuleConfig.xml': MODULE.encode('utf-8'),
                     'fomod/info.xml': INFO.encode('utf-8'),
                     'README.txt': README.encode('utf-8')})
    output.parent.mkdir(parents=True, exist_ok=True)
    temp = output.with_suffix('.zip.tmp')
    with ZipFile(temp, 'w', compression=ZIP_DEFLATED, compresslevel=9) as archive:
        for name, data in sorted(contents.items()):
            archive.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(temp) as archive:
        if archive.testzip() is not None or any(archive.read(name) != data for name, data in contents.items()):
            raise ValueError('Installer read-back verification failed')
    temp.replace(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--package', type=Path, default=Path('out/VillageFactory-v1'))
    parser.add_argument('--output', type=Path, default=Path('out/VillageFactory-v1.0.0-FOMOD.zip'))
    args = parser.parse_args()
    build(args.package, args.output)
    print(args.output)
