# VF001 runtime inventory

Inspection began 2026-12-30 05:23 +07:00. Windows 10.0.26300 x64, PowerShell 7.6.9. Planning v1.1, G16. No prerequisite tasks.

The owner supplied the Steam installation directory. Its steamapps layout and steam_api64.dll support that identification. SkyrimSE.exe matches 1.7.104.0. Both SKSE binaries report 0, 2, 3, 1 (2.3.1). All four PE machine fields are 8664 (AMD64). All five candidate masters are present. Hashes identify this installation for repeat checks. They do not establish file authenticity, active load order or successful startup.

## Local measurements

```text
File | Bytes | PE machine (hex) | File version | SHA-256
SkyrimSE.exe | 37910440 | 8664 | 1.7.104.0 | 846EFCCF0C1374D71F892907F46549560F2FCB0A75CB87A3EED438BAA0F1402F
skse64_loader.exe | 255752 | 8664 | 0, 2, 3, 1 | CDE6AE26E7340A59C72FC113E7E5534087DB5A86B7CB833876D2D1D84A39DD59
skse64_1_7_104.dll | 1210120 | 8664 | 0, 2, 3, 1 | D5158F8C61A2257138692940ED27048C40D6FF62676E64791BDC83D4549FB94E
steam_api64.dll | 298384 | 8664 | 07.40.51.27 | 1DB3FD414039D3E5815A5721925DD2E0A3A9F2549603C6CAB7C49B84966A1AF3
Data/Skyrim.esm | 249752131 | - |  | E198C3B85E5E48E0C92A6580D8F66E644256B68D812EE32B61735CF9B753DF73
Data/Update.esm | 19121864 | - |  | B298B0F65FA0127FD13C1F5EF6BB30EAF9D21FD19F5E6F8F91F829C9007D3280
Data/Dawnguard.esm | 25884488 | - |  | FC8F92CB7ED55217046EE96B84CAA54C058C12F7C408AC2A71DA880A7BD3EAB7
Data/HearthFires.esm | 3979105 | - |  | 0F681496771E6D1983C6C1C9DD6602964068837F015BFA21E69A149C3B050047
Data/Dragonborn.esm | 64664159 | - |  | 635F21A938A17B8677F524CF41210933AFC7F23820F2E210AB3BB6D3CD837046
```

## Reproduce the read-only inventory

Set `$game` to the approved installation folder in PowerShell. Paths in this report are relative to that folder.

```powershell
[System.Runtime.InteropServices.RuntimeInformation]::OSDescription
[System.Runtime.InteropServices.RuntimeInformation]::OSArchitecture
$PSVersionTable.PSVersion.ToString()
foreach ($file in 'SkyrimSE.exe','skse64_loader.exe','skse64_1_7_104.dll','steam_api64.dll','Data/Skyrim.esm','Data/Update.esm','Data/Dawnguard.esm','Data/HearthFires.esm','Data/Dragonborn.esm') {
    $item = Get-Item -LiteralPath (Join-Path $game $file)
    $machine = '-'
    if ($item.Extension -in '.exe','.dll') {
        $reader = [IO.BinaryReader]::new($item.OpenRead())
        try {
            $reader.BaseStream.Position = 60
            $reader.BaseStream.Position = $reader.ReadUInt32()
            if ($reader.ReadUInt32() -ne 0x4550) { throw 'Invalid PE signature' }
            $machine = '{0:X4}' -f $reader.ReadUInt16()
        } finally { $reader.Dispose() }
    }
    $hash = (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash
    "$file | $($item.Length) | $machine | $($item.VersionInfo.FileVersion) | $hash"
}
```

## Existing log and recovery evidence

The owner approved checking Windows Documents. The existing SKSE/skse64.log (31,054 bytes, last written 2026-12-29 19:37:10 UTC) reports version 2.3.1 and runtime code 01070680. SKSE/skse64_loader.log references 1.7.104.0 and skse64_1_7_104.dll. This is evidence of a previous session. It does not identify an isolated baseline or prove a clean start and reload.

The default Saves folder contains save and co-save entries. No .bak matches or clearly identified backup subdirectory appeared in that limited check. No save contents were read. Recovery copy and profile A remain unverified. No private paths, save identifiers or plugin lists were retained.

```powershell
$docs=[Environment]::GetFolderPath('MyDocuments')
$root=Join-Path $docs 'My Games/Skyrim Special Edition'
$log=Join-Path $root 'SKSE/skse64.log'
Get-Item -LiteralPath $log | Select-Object Length,LastWriteTimeUtc
Get-Content -LiteralPath $log -First 1 | Select-String -Pattern 'version = [0-9.]+ [0-9A-Fa-f]+' | ForEach-Object { $_.Matches.Value }
Get-Content -LiteralPath $log | Where-Object {$_ -match '^SKSE64 runtime: (init complete|deinit|shutdown)'} | Select-Object -First 3
Get-Content -LiteralPath (Join-Path $root 'SKSE/skse64_loader.log') | Select-String -Pattern '1\.7\.104\.0|skse64_1_7_104\.dll|01070680|launching game|successfully injected' -AllMatches | ForEach-Object {$_.Matches.Value}
$saves=Join-Path $root 'Saves'
Get-ChildItem -LiteralPath $saves -File | Where-Object Name -Match '\.(bak|ess|skse)(\.bak\d*)?$' | Group-Object Extension | Select-Object Count,Name
Get-ChildItem -LiteralPath $saves -Directory | Where-Object Name -Match 'backup|test|disposable' | Measure-Object | Select-Object Count
Get-ChildItem -LiteralPath $docs -Directory | Where-Object Name -Match 'skyrim' | ForEach-Object { $_.Name -match 'backup|saves|disposable|test' }
```

## T01 and dependencies

BLOCKED, T01 NOT_RUN. No game launch, build, installation or game changes. Resume VF001 with an identified recovery backup and isolated profile A (official masters, SKSE and native prerequisites only). Verify clean launch, new game and load with corresponding version logs. D-006 assigns the controlled unsupported-runtime rejection and safe warning to VF003. Keep T01 open until both parts pass. VF002 requires VF001 verification.


## Manager check, 2026-12-30 05:28 +07:00

The owner chose an existing backup. No save was copied. The default game folder has 13 matching save/co-save basenames. None is identified as a separate backup. The manager workspace has one profile directory with two text files and neither Saves nor Ini. Its data/save_backups directory is absent. A backup elsewhere remains possible.

The manager source (src-tauri/src/lib.rs, launch_skse64 around lines 833-990) can deploy into the game Data folder and runs settings and plugin synchronization before launching the loader. No save redirection was established in this path. Profile creation in crates/smm-core/src/profile.rs alone does not establish runtime isolation. No manager or game execution. No edits to either installation.

Read-only checks from the owner-specified manager directory

```powershell
Test-Path data/save_backups
Get-ChildItem data/profiles -Directory | ForEach-Object {
    Test-Path (Join-Path $_.FullName Saves)
    Test-Path (Join-Path $_.FullName Ini)
}
Get-ChildItem data/profiles -Recurse -File | Group-Object Extension | Format-Table Name,Count
(Get-Content src-tauri/src/lib.rs)[832..1005] | Select-String 'profile|sync|deploy|launch|spawn|command|current_dir|save|ini|game_dir|loader'
Get-Content crates/smm-core/src/profile.rs -First 62
```

Resume with a reference to the existing recovery copy and evidence of a clean isolated SKSE launch, start and load. Alternatively identify an isolated installation and profile where these checks can run without altering live data.

## VF001-A workspace profile

The owner requested a separate profile beside the planning folder. The new VF001-Test directory has its own data/smm.db and data/settings.json. The single active row belongs only to this new database. No manager executable was started. Its game root points to an empty Game directory, so no launch is possible from this configuration. Do not use the live manager's Smart Launch for this test.

Creation used Python 3.12.10 with sqlite3. Applied 14 table and index definitions and missing column migrations from the supplied manager's crates/smm-core/src/db.rs. Used profile.rs for the Saves and Ini layout and settings.rs for the four path keys. Set VF001-A to 1.7.104.0 with clean local INIs (windowed), empty save and plugin lists. No game content, database, credentials or saves copied. The live Data folder had 69 ESP files and 42 DLLs under SKSE/Plugins. Changing plugins.txt alone cannot isolate that installation.

The following read-only check passed from the workspace parent. Run as Python standard input with python -B -. This verifies storage isolation only. A real test needs an isolated runtime with verified write destinations for Documents, logs, saves, configuration and plugin lists. The manager can deploy and synchronize files during launch.

```python
from pathlib import Path
import json,sqlite3
root=Path('VF001-Test').resolve(strict=True)
assert root.parent==Path.cwd()
cfg=json.loads((root/'data/settings.json').read_text())
assert set(cfg)=={'game_root','local_appdata_skyrim','downloads_dir','staging_root'}
db=sqlite3.connect((root/'data/smm.db').as_uri()+'?mode=ro&immutable=1',uri=True)
assert db.execute('pragma integrity_check').fetchone()==('ok',)
(row,)=db.execute('select name,game_version,save_dir,ini_dir,active from profiles').fetchall()
assert row[:2]==('VF001-A','1.7.104.0') and row[4]==1
for t in ['profile_mods','mods','plugins']:
    assert db.execute('select count(*) from '+t).fetchone()==(0,)
for path in [*cfg.values(),*row[2:4]]:
    assert Path(path).is_dir() and Path(path).resolve(strict=True).is_relative_to(root)
for p in [root,*root.rglob('*')]:
    assert not p.is_junction() and not p.is_symlink()
    if p.is_file(): assert p.stat().st_nlink==1
assert not list(Path(row[2]).iterdir())
assert set(f.name for f in Path(row[3]).iterdir())=={'Skyrim.ini','SkyrimPrefs.ini'}
assert not list((Path(cfg['game_root'])/'Data').iterdir())
for d in [Path(row[2]).parent,Path(cfg['local_appdata_skyrim'])]:
    for f in ['plugins.txt','loadorder.txt']: assert (d/f).read_bytes()==b''
print('PASS: independent profile database, six local paths, no links, no mods, empty saves and Data, local INIs and plugin lists')
db.close()
```

## Recovery search and runtime availability

The filename search covered the user home, C drive game and program directories, ProgramData, D and E. It excluded system and selected cache, source dependency and application directories, skipped inaccessible entries and did not follow links. No live saves were opened or copied. The 129 default entries are live files. There was no second SkyrimSE.exe or separate .ess or .skse set in the results. The Skyrim directory under the backup root held a screenshot. The Steam app-specific userdata check returned metadata only. Ten matching game or mod archive listings checked with tar.exe -tf contained no saves. Other archive names, offline media and remote backups remain unverified. A backup cannot be inferred from a sync metadata file.

Search from the workspace with PowerShell (keep paths private)

```powershell
$hits=rg --files --hidden --no-ignore --no-messages -j 5 -g '!**/node_modules/**' -g '!**/.git/**' -g '!**/Windows/**' -g '!**/$RECYCLE.BIN/**' -g '!**/System Volume Information/**' -g '!**/AppData/Local/Packages/**' -g '!**/AppData/Local/Google/**' -g '!**/AppData/Local/Microsoft/**' -g '!**/.codex/**' -g '!**/Users/Default/**' -g '!**/Users/Public/**' -g '!**/Users/*/NTUSER*' -g '*.ess' -g '*.skse' -g '*.ess.*' -g '*.skse.*' -g 'Save*.bak' -g 'Save*.zip' -g '*[Ss]kyrim*.zip' -g '*[Ss]kyrim*.7z' -g '*[Ss]kyrim*.rar' -g '*[Ss]aves*.7z' -g '*[Ss]aves*.rar' -g 'ModOrganizer.exe' -g 'Vortex.exe' -g 'Sandboxie*.exe' -g 'SkyrimSE.exe' $HOME 'C:\games' 'C:\Program Files' 'C:\Program Files (x86)' 'C:\ProgramData' D:\ E:\ ;
$hits | Group-Object { Split-Path $_ -Parent } | Select-Object Count
```

Repeated the nine SHA-256 comparisons after profile creation. All matched. T01 NOT_RUN. No new game, save, reload or deployment.

## VF001-A private backup and runtime staging

D-008 supersedes the earlier backup restriction. The previous empty-Data check applies only to the initial profile. Run the post-staging check below for the populated workspace.

The recovery copy is VF001-Test/Backups/20261230-053922/Saves, outside the planning and game directories, on the same disk as the originals. It protects against subsequent edits, not disk loss. PowerShell copied all .ess and .skse files with overwrite disabled and retained their relative paths. SHA256.csv in the private backup directory records names, byte counts, UTC timestamps and SHA-256 values. Its SHA-256 is AA572C62B6D96D7525416370AE44764F55248934B3F0761689841EB40AECC378. Source and destination hashes matched twice. Timestamps and lengths also matched. Total 435,860,157 bytes, 99 saves and 30 co-saves, with 13 matching basename pairs. Preserved all unmatched files. No restoration into live storage. No game-level loadability claim.

The local Steam installation record identified build 24914197 and English depots 489831, 489832 and 489833. Each selected source file had its full SHA-1 digest present in a corresponding cached depot manifest. This checks consistency with local data and does not validate a remote signature. Separate file copies were checked against both source SHA-1 and SHA-256. Profile A uses the five masters, 17 base archives, official resource pack, intro video, runtime and default settings. The original Skyrim.ccc is present. Optional CC packages and loose mod files are excluded.

The local SKSE64 2.3.1 archive SHA-256 is 7BAD616ED360823A027F8828801D91E3A4AA2EACD952023AF7F3E31ADB2AE250. Listed with tar.exe -tf and read selected members with tar.exe -xOf. Both executables (loader and runtime DLL) matched the previously inspected files byte for byte. Included 62 compiled SKSE scripts and no third-party plugins. Private indexes are Steam-files.csv and SKSE-files.csv in VF001-Test.

No live manager launch, Steam validation, external installation, profile switch or live game write. Get-VM returned a permissions error. WindowsSandbox.exe and wsb.exe were unavailable. The local manager database does not establish which Documents and LocalAppData paths a launched process would use. Confirm private settings, log, save, load order and Steam synchronization destinations before a real T01 launch.

### Post-staging integrity check

Use Python 3.12 from the parent of VillageFactory_Planning via python -B - with this block as standard input. It checks the original snapshot before any launch. Reassess expected outputs separately if game logs or test saves exist later. Keep private indexes local.

```python
from pathlib import Path
import json,sqlite3
root=Path('VF001-Test').resolve(strict=True)
assert root.parent==Path.cwd()
cfg=json.loads((root/'data/settings.json').read_text())
assert set(cfg)=={'game_root','local_appdata_skyrim','downloads_dir','staging_root'}
db=sqlite3.connect((root/'data/smm.db').as_uri()+'?mode=ro&immutable=1',uri=True)
assert db.execute('pragma integrity_check').fetchone()==('ok',)
(row,)=db.execute('select name,game_version,save_dir,ini_dir,active from profiles').fetchall()
assert row[:2]==('VF001-A','1.7.104.0') and row[4]==1
for t in ['profile_mods','mods','plugins']:
    assert db.execute('select count(*) from '+t).fetchone()==(0,)
for path in [*cfg.values(),*row[2:4]]:
    assert Path(path).is_dir() and Path(path).resolve(strict=True).is_relative_to(root)
for p in [root,*root.rglob('*')]:
    assert not p.is_junction() and not p.is_symlink()
    if p.is_file(): assert p.stat().st_nlink==1
assert not list(Path(row[2]).iterdir())
assert set(f.name for f in Path(row[3]).iterdir())=={'Skyrim.ini','SkyrimPrefs.ini'}
assert Path(cfg['game_root'])==root/'Game'
for d in [Path(row[2]).parent,Path(cfg['local_appdata_skyrim'])]:
    for f in ['plugins.txt','loadorder.txt']: assert (d/f).read_bytes()==b''
print('PASS: independent profile database, six local paths, no links, no mods, empty saves, local INIs and plugin lists')
db.close()
import hashlib,csv
def read_index(path):
    with path.open(encoding='utf-8-sig',newline='') as stream:
        return list(csv.DictReader(stream))
def check_tree(folder,records):
    expected={r['File'].replace('\\','/'):r for r in records}
    actual={p.relative_to(folder).as_posix():p for p in folder.rglob('*') if p.is_file()}
    assert len(records)==len(expected) and actual.keys()==expected.keys()
    for rel,p in actual.items():
        r=expected[rel]
        assert p.stat().st_size==int(r['Bytes'])
        with p.open('rb') as f:
            assert hashlib.file_digest(f,'sha256').hexdigest()==r['SHA256'].lower()
    print('PASS',folder.name,len(actual),sum(p.stat().st_size for p in actual.values()))
backup=root/'Backups'/'20261230-053922'
check_tree(backup/'Saves',read_index(backup/'SHA256.csv'))
steam=read_index(root/'Steam-files.csv')
skse=read_index(root/'SKSE-files.csv')
assert len(steam)==36 and len(skse)==64
assert sum(r['File'].endswith('.pex') for r in skse)==62
assert {r['File'] for r in steam+skse if r['File'].lower().endswith('.dll')}=={'skse64_1_7_104.dll','steam_api64.dll','bink2w64.dll'}
assert not any(r['File'].lower().endswith(('.ess','.skse','.esp')) for r in steam+skse)
check_tree(root/'Game',steam+skse)

```

### Verified snapshot at 2026-12-30 05:46:38 +07:00

PASS for the profile database and six private paths, no links or hard-linked files, empty test saves, no configured mods, all 129 backup files and exactly 100 runtime files (14,493,281,662 bytes). The runtime comprises 36 Steam files and 64 SKSE files. Both inventories matched disk on a fresh SHA-256 read.

| Index | SHA-256 |
|---|---|
| Steam-files.csv | 313E7457AD4342D1E4055239E1D89CD3C29B0ADA6D1FB0FEE3120AAEF620BE41 |
| SKSE-files.csv | CB8E425083BC4E7430229736D03B98A24B0B7E1B78AA69CB46E41A201E5DB5BD |

T01 NOT_RUN. For the next test use a dedicated Windows test environment with no access to live data, private Steam state and no cloud propagation to the live session. Verify the actual runtime paths before launching. Capture the SKSE initialization version and results of starting a new game, saving and loading a disposable save. Do not load the backup into the clean profile. D-006 still applies.

## D-009 Windows Sandbox

Windows 11 Pro x64 build 26300. Get-VM lacked permission. The built-in Containers-DisposableClientVM feature was disabled. Used the administrator prompt for DISM.exe /Online /Enable-Feature /FeatureName:Containers-DisposableClientVM /All /NoRestart /LimitAccess. Result 3010. Get-CimInstance Win32_OptionalFeature showed InstallState 1 after setup and Windows servicing indicated a restart was pending. The launcher was unavailable. No reboot initiated.

VF001-Test/Sandbox/VF001-A.wsb requests 8192 MB and virtual GPU support. Clipboard, microphone, camera and printer redirection disabled. The only mappings are Sandbox/Bootstrap and Game/Data, both read-only. No backup folder, host user data or mod manager shared. SteamSetup.exe had a valid Valve signature and SHA-256 7D3654531C32D941B8CAE81C4137FC542172BFA9635F169CB392F245A0A12BCB. Offline XML, command syntax, path, link, count, size and installer checks passed. Guest behavior remains untested.

After restart, open the configuration in Windows Sandbox. Confirm guest setup copied the runtime root and launched only the verified installer. Complete Steam setup in the guest and let the owner sign in privately. Disable Steam Cloud there before game launch, use offline mode and disconnect guest networking before testing. Confirm guest Documents, LocalAppData, saves and logs are private and empty of live data. Stop if Steam requests a replacement game download or tries to launch a different installation. Launch only the isolated SKSE loader. Verify version log, new game, disposable save and reload. Record redacted results before closing the disposable session. T01 NOT_RUN.
