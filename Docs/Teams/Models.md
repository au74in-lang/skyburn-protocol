# Skyburns Models

Owns Blender source, mesh export, LOD naming, pivots, collision, and imported static and skeletal meshes.

Folders: `Tools/Blender/`, `Content/Models/`, `SourceArt/`, `Docs/BlenderToUnrealPBR.md`.

This page is the manual checklist. Generators cannot finish the Unreal Animation Blueprint graph.

## What landed in this pass

- Four original ship hulls with separate canopy, landing gear, engines, thruster sockets, LOD0/1/2, and UCX collision.
- Modular props: neutral loot crates, vault terminal, locker, display case, low and high cover, crate stack, door, slots, roulette, blackjack, dice, and 4 m station modules.
- Four original guns with `SOCKET_Muzzle`, `SOCKET_Sight`, and `SOCKET_Grip`.
- Male and female pilots from MakeHuman CC0 bodies, both scaled to 1.78 m, bound to UE5 Manny bone names, with simple blockout clips for idle, walk, run, crouch, jump, fall, vault, ADS, and hit react.
- MakeHuman skin and cloth PNGs are stored in `Content/Models/Textures/` because root `.gitignore` skips `SourceArt/**/*.png`. Mesh sources stay in `SourceArt/ThirdParty/MakeHuman/`.
- Editor Python: `Tools/Blender/unreal_import_models.py` and `Tools/Blender/unreal_setup_animbp.py`.

Play still loads Manny/Quinn from `/Game/Characters/Mannequins/Meshes/` when those Epic assets exist. The generated pilots live under `/Game/Models/Characters/` until Skyburns Gameplay switches the load path in a contract change.

## Rebuild sources

```bat
blender --background --python Tools/Blender/generate_all.py
```

## Import meshes in Unreal 5.9

1. Compile the C++ project and open `SkyburnProtocol.uproject`.
2. Enable Python Editor Script Plugin if it is off.
3. **Tools → Execute Python Script** and choose `Tools/Blender/unreal_import_models.py`.
4. Confirm static meshes appear under `/Game/Models/Ships`, `/Game/Models/Props`, and `/Game/Models/Weapons`.
5. Confirm skeletal meshes appear under `/Game/Models/Characters`.
6. Import `T_*_BC` as sRGB, `T_*_N` as Normal, `T_*_ORM` as linear masks.
7. After Skyburns Art creates `/Game/Materials/M_SkyburnProtocolPBR`, assign BC / N / ORM on each mesh.
8. Drop a 1 m crate next to a mannequin. The crate side should read about 100 Unreal units. If it is 100 times off, re-export; do not scale the actor.

FBX import defaults used by the Python importer: Convert Scene on, Convert Scene Unit on, Force Front X Axis off. After import, ships and guns should face +X.

## Characters Austin still adds

The generated pilots are realistic adult humans, not blobs. Production play should still use Epic mannequins or MetaHumans.

1. **Add → Add Feature or Content Pack**.
2. Add the **Third Person** pack, or import UE5 Manny and Quinn.
3. Confirm `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple` or `SKM_Quinn_Simple`.
4. Keep both bodies at the same height. Capsule radius 42, half-height 89 in current C++ (`1.78 m`). Visual helmets do not change the head hitbox.
5. If a MetaHuman is used later, retarget it onto the Manny skeleton. Do not give male and female different capsule sizes.

## Animation Blueprint

C++ already fills `USkyburnProtocolAnimInstance`: `Speed`, `Direction`, `VerticalSpeed`, `bIsInAir`, `bIsCrouched`, `bIsSprinting`, `bIsADS`, `bIsVaulting`, `bHitReact`, `FootIKAlpha`, `bUseFullBodyIK`, `bUseControlRig`. Vaulting writes Motion Warping target `VaultTarget`.

### Python shell

1. Import a skeleton first (Manny/Quinn or the generated pilot).
2. **Tools → Execute Python Script** → `Tools/Blender/unreal_setup_animbp.py`.
3. The script creates `/Game/Models/Animation/ABP_SkyburnProtocol` parented to `USkyburnProtocolAnimInstance` when the class is compiled.
4. It also creates empty `BS_Locomotion` (Direction −180..180, Speed 0..920) and `BS_Crouch` (Speed 0..315).

UE 5.9 Python cannot add state-machine nodes, FBIK, or montage notifies. Do the clicks below.

### State machine

1. Open `ABP_SkyburnProtocol`.
2. In AnimGraph, add a **State Machine** named `Locomotion`.
3. Add states: `Idle`, `Walk`, `Run`, `Crouch`, `Jump`, `Fall`, `Vault`, `ADS`.
4. Entry goes to `Idle`.
5. Transitions:
   - Idle → Walk when `Speed > 20` and not crouched and not in air.
   - Walk → Run when `Speed > 650` or `bIsSprinting`.
   - Walk/Run → Idle when `Speed <= 20`.
   - Any ground state → Crouch when `bIsCrouched`.
   - Crouch → Idle/Walk when `bIsCrouched` is false.
   - Ground → Jump when `bIsInAir` and `VerticalSpeed > 0`.
   - Jump → Fall when `VerticalSpeed <= 0`.
   - Fall → Idle when `bIsInAir` is false.
   - Any → Vault when `bIsVaulting`.
   - Vault → Idle when `bIsVaulting` is false.
   - Ground → ADS when `bIsADS`. ADS can also be a layered blend on the upper body instead of a full-body state.
6. Crossfade 0.15–0.20 s, matching the design note that animation states crossfade.

### Locomotion blend spaces

1. Open `BS_Locomotion`.
2. Add samples: idle at Speed 0, walk at Speed 600, run at Speed 920, with Direction −180, −90, 0, 90, 180 if strafe clips exist.
3. In Walk and Run, use a **Blendspace Player** driven by `Direction` and `Speed`.
4. Repeat for `BS_Crouch` with crouch idle and crouch walk, max speed 315.
5. Until Epic or Fab locomotion clips are imported, the generated `A_Idle`, `A_Walk`, `A_Run`, and `A_Crouch` clips can fill the samples. They are blocking, not shipped motion.

### Full-body IK, foot IK, Control Rig

1. Create an IK Rig for the Manny skeleton. Add solvers for feet and hands.
2. In the AnimBP after the state machine, add **Two Bone IK** or **FBIK** for `ik_foot_l` and `ik_foot_r`. Drive alpha with `FootIKAlpha` (C++ sets this to 0 in air or while vaulting).
3. Enable the FBIK chain only when `bUseFullBodyIK` is true.
4. Add a **Control Rig** node that uses the mannequin Control Rig. Set its alpha from `bUseControlRig`.
5. Keep hand IK targets on `ik_hand_l` / `ik_hand_r` for weapon hold and ADS.

### Vault and Motion Warping

1. Create montage `AM_Vault` from the vault clip.
2. Add a **Motion Warping** notify state.
3. Set Warp Target Name to `VaultTarget`.
4. Warp translation and rotation. C++ already calls `AddOrUpdateWarpTargetFromLocationAndRotation("VaultTarget", ...)`.
5. In the Vault state, play `AM_Vault` on the DefaultSlot.

### Hit reactions

1. Create montages `AM_HitReact_Front`, `AM_HitReact_Back`, `AM_HitReact_Left`, `AM_HitReact_Right`.
2. In the AnimBP Event Graph, when `bHitReact` becomes true, play the montage that matches hit direction.
3. Use DefaultSlot so locomotion can resume after the montage.
4. The generated `A_HitReact` clip is a placeholder flinch.

### Assign the AnimBP

1. Open the playable skeletal mesh component on the character, or set Anim Class on a Blueprint child if one is added later.
2. Current C++ calls `SetAnimInstanceClass(USkyburnProtocolAnimInstance::StaticClass())`. After `ABP_SkyburnProtocol` exists, change that assignment in a Skyburns Gameplay PR, or set Anim Class on the mesh in the editor and confirm Play uses the Blueprint.

## Ship animation sockets

Each hull FBX keeps separate canopy and gear meshes plus empties:

- `SOCKET_Thruster_*` for engine VFX
- `SOCKET_Canopy`
- `SOCKET_Gear` on the Loan Skiff
- `SOCKET_Muzzle` / wing muzzles on armed ships
- Holdfast also has `SOCKET_Cargo_L` and `SOCKET_Cargo_R`

Skyburns Vehicles owns the ship pawn. Skyburns Models delivers the meshes. Collision boxes on the pawn still match the old greybox until Skyburns Vehicles resizes them.

## Honest quality

Procedural ships, props, and guns are readable blockouts with panel textures, sockets, and LODs. They are not hero hard-surface. Needlewake reads as a winged fighter, Holdfast as a four-engine hauler, Loan Skiff as a yellow rental brick. Panel lines are mostly texture, not modeled grooves.

MakeHuman bodies are realistic humans at shared height. The female pilot now wears a full covering flight suit generated from the body, and clothing is inflated to reduce clipping. Helmets are still simple shells. Auto-weights and locomotion clips remain unfinished.

Hand-modeled or Fab / Megascans / MetaHuman work still needed:

- Hero ship hulls, interiors, landing-gear mechanics
- Weapon first-person meshes and proper iron sights
- Fitted flight suits, helmets that share the same head hitbox
- Production locomotion, vault, and hit-react animation
- Station kit that tiles without gaps
- Casino props with readable game surfaces

## Scale and naming contract

- Centimeters in Unreal, meters in Blender
- Props: pivot at bottom center
- Weapons: pivot at the grip
- Ships: pivot at the hull origin, gear down on Z = 0
- Meshes: `SM_Name_LOD0` / `LOD1` / `LOD2`
- Maps: `T_Name_BC`, `T_Name_N`, `T_Name_ORM`
- Collision: `UCX_SM_Name_LOD0`
