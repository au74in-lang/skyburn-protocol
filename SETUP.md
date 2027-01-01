# Setup for a first Unreal project

Use **Unreal Engine 5.5**. The `.uproject` file is locked to that version.

## 1. Install Epic Games Launcher and Unreal Engine 5.5

1. Download the Epic Games Launcher from epicgames.com.
2. Sign in.
3. Open **Unreal Engine** → **Library**.
4. Click **+** and install **5.5**.
5. Under 5.5 options, keep **Starter Content** optional. Templates are not required.

## 2. Install Visual Studio 2022

1. Install Visual Studio 2022 Community.
2. In the installer, check **Game development with C++**.
3. Also check **.NET desktop development** if the installer asks for a default workload companion.
4. Finish the install and reboot if Windows asks.

## 3. Install Git and Git LFS

Pick one:

- Git for Windows from git-scm.com, then run `git lfs install`.
- Or GitHub Desktop, which includes Git LFS.

## 4. Get the project

Clone this repository to a short path such as `C:\Driftwake`.

## 5. Generate project files and build

1. Right-click `Driftwake.uproject` → **Generate Visual Studio project files**.
2. Open `Driftwake.sln`.
3. Set the solution configuration to **Development Editor** and **Win64**.
4. Build the **DriftwakeEditor** project.
5. If the build asks for a missing compiler or Windows SDK, open the Visual Studio installer and add those under Game development with C++.

## 6. Open the editor

1. Double-click `Driftwake.uproject`.
2. If Unreal asks to rebuild modules, click **Yes**.
3. Enable these plugins if the editor asks: Enhanced Input, Niagara, MetaSound, Motion Warping, IK Rig, Control Rig, Full Body IK, Geometry Cache/Chaos, PCG, Water, Python Editor Script Plugin.

## 7. Run the Python bootstrap once

1. **Edit → Plugins** and confirm **Python Editor Script Plugin** is on.
2. **Tools → Execute Python Script**.
3. Choose `Content/Python/driftwake_bootstrap.py`.
4. Watch the Output Log for `[Driftwake]` lines.
5. After maps exist, set **Project Settings → Maps & Modes → Game Default Map** to `/Game/Maps/L_Haven`.

Until that map exists, Play uses `/Engine/Maps/Entry` and C++ builds a greybox.

## 8. Import free mannequins

1. In the editor, open **Add → Add Feature or Content Pack**.
2. Add the **Third Person** pack, or import UE5 Manny/Quinn.
3. Confirm the mesh lands at `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple` or `SKM_Quinn_Simple`.
4. Characters stay full-size humans. Do not replace them with blobs.

## 9. Play

1. Read `Docs/DesignBlueprint.md` for the version-3-stable rules.
2. Click **Play**.
3. WASD move, Shift sprint, C or Ctrl crouch, Space jump, right mouse ADS, V camera, X shoulder, E interact, Tab inventory, 1–6 hotbar, M map, F3 debug.
4. Walk to the Loan Skiff, press E to enter, fly up, hold E above the atmosphere line to open the star map.
5. F bail leaves the ship at any speed.

## 10. Hand work the scripts cannot finish

These need editor clicks. Exact steps are also in `ROADMAP.md`.

- Animation Blueprint state machine, blend spaces, FBIK, foot IK, Control Rig
- Vault montage with Motion Warping notify named `VaultTarget`
- Niagara systems: `NS_Muzzle`, `NS_Dust`, `NS_Sparks`, `NS_Smoke`, `NS_EngineExhaust`
- MetaSounds named `MS_<Event>_T<tier>_V1` through `V3`
- Chaos Geometry Collections for crates, glass, and cover
- Convolution reverb assets on interior Audio Volumes
- Ashwake landscape sculpt, Water river, PCG foliage
- Master material `M_DriftwakePBR`
