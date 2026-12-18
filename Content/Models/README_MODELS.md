# CUMILLA CITY character models (open license, from GitHub)

Downloaded 2026-12-18. No ripped/commercial game assets. Both CC0 1.0
(public domain): commercial use OK, attribution NOT required (credit
Quaternius / Kay Lousberg in game credits anyway as good practice).
License texts are kept next to the models in this folder.

## 1. Hero (main player base)
- File: `CumillaHero_Quaternius_human_male_CC0.glb` (35,190,592 bytes)
- Source repo: https://github.com/NafisRayan/Animate-Rigged-Humanoid-No-Blender
  (file `test/human_male.glb`, unchanged; SHA-256
  853d0a785345afadc3ed423bd3bb72144debe00cd0bb52c258e00387ab40f162)
- Original artist: Quaternius (Universal Base Characters +
  Universal Animation Library), https://quaternius.com
- License: CC0 1.0 — see LICENSE_Quaternius_Characters_CC0.txt and
  LICENSE_Quaternius_Animations_CC0.txt (copied from that repo)
- Verified by parsing the GLB: glTF 2.0 binary, 3 meshes
  (Face, Face.001, body), ~8,483 verts / ~14,318 tris, 1 skin,
  65 joints, 3 materials (hair, eyes, body), 7 embedded PNG textures,
  height ~1.81 m (bbox y -0.01..1.81), feet at origin.
- 86 animation clips included, among them: Idle_Loop, Walk_Loop,
  Jog_Fwd_Loop, Sprint_Loop, Jump_Start / Jump_Loop / Jump_Land,
  Crouch_Idle_Loop, Crouch_Fwd_Loop, Punch_Jab, Punch_Cross,
  Driving_Loop, Interact, PickUp_Table, Sitting_*, Death01, Hit_*,
  Swim_*, Zombie_* (full list inside the GLB).
- File is large mostly because of 86 clips + textures. In Unreal,
  import only the clips the game uses and cap texture size
  (1024) for Mali phones. Do not ship all 86 clips in the APK.

## 2. Hooded NPC / backup hero
- File: `NPC_RogueHooded_KayKit_CC0.glb` (3,597,652 bytes)
- Source repo: https://github.com/KayKit-Game-Assets/KayKit-Character-Pack-Adventures-1.0
  (file addons/kaykit_character_pack_adventures/Characters/gltf/Rogue_Hooded.glb)
- Original artist: Kay Lousberg (KayKit Adventurers)
- License: CC0 — see LICENSE_KayKit_CC0.txt (repo LICENSE.txt)
- Verified: glTF 2.0 binary, 12 meshes (body parts + held props as
  separate nodes, hide weapon nodes for civilians), ~5,586 verts /
  ~6,035 tris, 1 skin, 41 joints, 1 embedded PNG texture atlas,
  76 clips (Idle, Walking_A/B/C, Running_A/B, Jump_*, 
  Unarmed_Melee_Attack_Punch_A/B, Death_A/B, Sit_*, Interact...).
- Stylized low-poly hooded figure; useful as NPC base or fallback
  if the hero import misbehaves. Not realistic.

## Backup candidate (not downloaded)
- Quaternius "Animated Human" single-mesh GLB (698,560 bytes,
  41 bones, ~1,578 tris, no texture, 8 clips Idle/Walk/Run/Jump/
  Punch/Death/Working): https://github.com/Glowin/messager
  (public/models/character.glb), CC0 per that repo's commit notes.
  Weaker than the hero above; use only if a tiny NPC is needed.
- Kenney Modular Characters (CC0): https://kenney.nl/assets/modular-characters

## Still to do (retexture / integration)
- DONE 2026-12-18: retexture painted by Tools/retexture_hero.py
  (triangle-by-triangle in UV space from 3D position) ->
  Textures/T_Hero_XenoHoodie_BaseColor.png (1024px, Mali-friendly)
  + Preview_front/back.png. Black hoodie, white X on back, black
  cargo with side pockets, white sneakers, warmer skin on head/hands.
  Still texture-only (no separate hoodie mesh; Blender hood later).
  In editor: import GLB, set body material base colour to this PNG,
  keep original normal/roughness.
- Unreal import: enable glTF import, import as Skeletal Mesh with
  animations, build AnimBP mapping Idle/Walk/Jog/Sprint/Jump/
  Crouch/Punch/Driving to the clips named above, hook to the
  existing HUD joystick/buttons, check scale (1.81 m) and facing.
- Neither model is photorealistic; they are clean rigged bases.
  Realism still needs the retexture, good lighting and, later,
  higher-detail original models.
