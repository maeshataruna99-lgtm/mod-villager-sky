# START HERE — Village Factory Development Guide

## Quick Workflow
Development runs directly to completion using offline automated tests and native builds. In-game testing is performed manually by the owner using SKSE runtime logs.

## 1. Build Native Plugin (`VillageFactory.dll`)
From `VillageFactory_Planning`:
```powershell
.\tools\build-v1.ps1 -CommonLibSource "C:\games\Mod Manager\tools\skse-build\CommonLibSSE-NG" -CommonLibBuild "C:\games\Mod Manager\tools\skse-build\DynamicAnimationCasting\build"
```
This builds:
- `out/VillageFactory-v1/SKSE/Plugins/VillageFactory.dll`
- `build/native/Release/VillageFactoryTests.exe` (pure C++ unit tests)

## 2. Run Automated Tests (Offline, No Skyrim Needed)
Run both C++ simulation tests and Python ESP/script tests in one command:
```powershell
.\tools\run-tests.ps1
```
Or individually:
```powershell
ctest --test-dir build/native -C Release --output-on-failure
python -m unittest discover -s tests -v
```

## 3. Generate `VillageFactory.esp` (When Editing `tools/valley.py`)
```powershell
python tools/valley.py "<path-to-Skyrim.esm>" out/VillageFactory-v1/VillageFactory.esp
```

If only the navigation generator changed, rebuild directly from the existing
Village Factory ESP. Existing terrain and record IDs are preserved.

```powershell
$esp = "out/VillageFactory-v1/VillageFactory.esp"
python -B tools/valley.py --from-valley $esp $esp
```

## 4. Owner In-Game Testing
1. Build the FOMOD archive with `python -B tools/build_installer.py`. In the mod manager, install `out/VillageFactory-v1.0.0-FOMOD.zip` as a local mod archive.
2. Enable `VillageFactory.esp` after its masters `Skyrim.esm` and `HearthFires.esm`. Launch through SKSE 2.3.1 for Steam Skyrim 1.7.104.0. Keep the matching `versionlib-1-7-104-0.bin` from Address Library under `Data/SKSE/Plugins` and the Microsoft Visual C++ x64 Redistributable installed.
3. Press **F6** for direct travel and **F7** for the Birchwater Vale board. Follow the [in-game checklist](IN_GAME_CHECKLIST.md).
4. Check `Documents\My Games\Skyrim Special Edition\SKSE\VillageFactory.log` (and `skse64.log`) for structured startup, load/save, planner, and error logs.
