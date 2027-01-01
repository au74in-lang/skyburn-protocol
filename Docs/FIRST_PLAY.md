# First Play on Haven

Checklist for Austin. Start here after cloning. Longer install notes are in `SETUP.md`.

## Before the editor

- [ ] Install Unreal Engine **5.9**
- [ ] Install Visual Studio 2022 17.14+ or Visual Studio 2026 with **Game development with C++**
- [ ] Install Git and run `git lfs install`
- [ ] Clone the repo to a short path such as `C:\SkyburnProtocol`
- [ ] Run `git lfs pull` so Models FBX files and previews are real files

## Build

- [ ] Right-click `SkyburnProtocol.uproject` → **Generate Visual Studio project files**
- [ ] Open `SkyburnProtocol.sln`
- [ ] Build **SkyburnProtocolEditor**, **Development Editor**, **Win64**
- [ ] Open `SkyburnProtocol.uproject` and rebuild modules if asked
- [ ] Enable Python Editor Script Plugin if it is off

## Editor scripts, in this order

- [ ] `Content/Python/skyburnprotocol_bootstrap.py`
- [ ] `Content/Art/Python/skyburnprotocol_art.py`
- [ ] `Content/Python/skyburnprotocol_world.py`
- [ ] `Tools/Blender/unreal_import_models.py`
- [ ] Optional: `Tools/Blender/unreal_setup_animbp.py`

## Maps and modes

- [ ] Confirm `/Game/Maps/L_Haven`, `L_Homestead`, and `L_Ashwake` exist
- [ ] Game Default Map is `/Game/Maps/L_Haven` in `Config/DefaultEngine.ini`
- [ ] Set GameMode Override: Haven `HavenGameMode`, Homestead `HomesteadGameMode`, Ashwake `AshwakeGameMode`
- [ ] Bootstrap copies the UE5 Mannequin into `/Game/Characters/Mannequins` when that folder is missing. Play uses Manny and Quinn. The custom pilot meshes stay on disk unused.

## Press Play

- [ ] Open `L_Haven` and click **Play**
- [ ] Spawn on Haven with 0 scrip, 100 health, no gun, Loan Skiff nearby
- [ ] Walk, sprint, jump, and look around the hangar and Neon Wake casino
- [ ] Press E on a casino table, Mira Quill, and the cosmetics shop
- [ ] Enter the Loan Skiff, start engines, take off, leave the atmosphere shell, and open the star map

## If Play starts on Entry

C++ still builds a greybox Haven. That is expected until the bootstrap maps exist. Finish the script list, then set the default map to `/Game/Maps/L_Haven`.
