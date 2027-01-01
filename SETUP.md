# Setup for a first Unreal project

Use **Unreal Engine 5.9**. The `.uproject` file is locked to that version.

This is the beginner path from a clean Windows PC to pressing Play on Haven. The short checklist is `Docs/FIRST_PLAY.md`.

## 1. Install Epic Games Launcher and Unreal Engine 5.9

1. Download the Epic Games Launcher from epicgames.com.
2. Sign in.
3. Open **Unreal Engine** → **Library**.
4. Click **+** and install **5.9**.
5. Under 5.9 options, keep **Starter Content** optional. Templates are not required.

## 2. Install Visual Studio

Unreal Engine 5.9 needs **Visual Studio 2022 17.14 or newer**, or **Visual Studio 2026**.

1. Install Visual Studio 2022 Community 17.14+, or Visual Studio 2026.
2. In the installer, check **Game development with C++**.
3. Also check **.NET desktop development** if the installer asks for a default workload companion.
4. Finish the install and reboot if Windows asks.

## 3. Install Git and Git LFS

Pick one:

- Git for Windows from git-scm.com, then run `git lfs install`.
- Or GitHub Desktop, which includes Git LFS.

Models meshes, previews, and heightmaps are stored in Git LFS. Clone without LFS and those files stay as pointer text.

## 4. Get the project

Clone this repository to a short path such as `C:\SkyburnProtocol`.

```bat
git clone <repo-url> C:\SkyburnProtocol
cd C:\SkyburnProtocol
git lfs pull
```

## 5. Generate project files and build

1. Right-click `SkyburnProtocol.uproject` → **Generate Visual Studio project files**.
2. Open `SkyburnProtocol.sln`.
3. Set the solution configuration to **Development Editor** and **Win64**.
4. Build the **SkyburnProtocolEditor** project.
5. If the build asks for a missing compiler or Windows SDK, open the Visual Studio installer and add those under Game development with C++.

## 6. Open the editor

1. Double-click `SkyburnProtocol.uproject`.
2. If Unreal asks to rebuild modules, click **Yes**.
3. Enable these plugins if the editor asks: Enhanced Input, Niagara, MetaSound, Motion Warping, IK Rig, Control Rig, Full Body IK, Geometry Cache/Chaos, PCG, Water, Landmass, Python Editor Script Plugin, Editor Scripting Utilities.

## 7. Run the editor Python scripts in this order

Run each script from **Tools → Execute Python Script**. Watch the Output Log.

1. `Content/Python/skyburnprotocol_bootstrap.py`  
   Creates `/Game/Maps/L_Haven`, `L_Homestead`, and `L_Ashwake`, input assets, audio attenuation, and content folders.
2. `Content/Art/Python/skyburnprotocol_art.py`  
   Builds master materials, imports LUTs, scaffolds Niagara under `/Game/VFX`, and writes planet post process.
3. `Content/Python/skyburnprotocol_world.py`  
   Places Haven, Homestead, and Ashwake layout, atmosphere volume, plot pads, vault markers, and searchlight routes.
4. `Tools/Blender/unreal_import_models.py`  
   Imports ships, props, weapons, and pilots from `Content/Models/`.
5. Optional: `Tools/Blender/unreal_setup_animbp.py`  
   Creates the AnimBP and blend-space shells. The state machine still needs the clicks in `Docs/Teams/Models.md`.

After maps exist, set **Project Settings → Maps & Modes → Game Default Map** to `/Game/Maps/L_Haven`. Also set each map's **World Settings → GameMode Override**:

- `L_Haven` → `HavenGameMode`
- `L_Homestead` → `HomesteadGameMode`
- `L_Ashwake` → `AshwakeGameMode`

Until those maps exist, Play uses `/Engine/Maps/Entry` and C++ builds a greybox.

## 8. Import free mannequins

1. In the editor, open **Add → Add Feature or Content Pack**.
2. Add the **Third Person** pack, or import UE5 Manny/Quinn.
3. Confirm the mesh lands at `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple` or `SKM_Quinn_Simple`.
4. Characters stay full-size humans. Do not replace them with blobs.

Play still works if the generated Models pilots are imported and the Epic mannequins are missing. The mannequins are the preferred playable bodies.

## 9. Play

1. Read `Docs/DesignBlueprint.md` for the version-3-stable rules.
2. Open `/Game/Maps/L_Haven` if it exists, otherwise stay on Entry.
3. Click **Play**.
4. WASD move, Shift sprint, C or Ctrl crouch, Space jump, right mouse ADS, V camera, X shoulder, E interact, Tab inventory, 1–6 hotbar, M map, F3 debug.
5. Walk to the Loan Skiff, press E to enter, fly up or sideways out of the atmosphere shell, wait out the Leaving atmosphere bar, then pick a planet on the star map.
6. Hold E to leave a parked ship. Hold E in the air to bail.

## 10. Hand work the scripts cannot finish

These need editor clicks. Team notes live in `Docs/Teams/`. `ROADMAP.md` has the longer list.

- Animation Blueprint state machine, blend spaces, FBIK, foot IK, Control Rig
- Vault montage with Motion Warping notify named `VaultTarget`
- Finish Niagara emitter graphs under `/Game/VFX`
- MetaSounds named `MS_<Event>_T<tier>_V1` through `V3`
- Chaos Geometry Collections for crates, glass, and cover
- Convolution reverb assets on interior Audio Volumes
- Ashwake landscape sculpt, Water river, PCG foliage
- Assign `M_SkyburnProtocolPBR` maps on imported Models meshes
