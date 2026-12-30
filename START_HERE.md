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

## 4. Owner In-Game Testing
1. Copy `out/VillageFactory-v1/VillageFactory.esp` and `out/VillageFactory-v1/SKSE/Plugins/VillageFactory.dll` into your mod manager staging folder (or test profile).
2. Enable `VillageFactory.esp` and launch Skyrim via `skse64_loader.exe`.
3. Press **F7** in-game to open the Birchwater Vale board.
4. Check `Documents\My Games\Skyrim Special Edition\SKSE\VillageFactory.log` (and `skse64.log`) for structured startup, load/save, planner, and error logs.
