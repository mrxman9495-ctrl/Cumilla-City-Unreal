# CUMILLA CITY — Unreal Engine 5 (by XENO)

Original open-world Cumilla for Android. Name stays CUMILLA CITY.
Target phones: Infinix NOTE 50S 5G (primary), Samsung Galaxy A07 (fallback),
both Mali GPUs, landscape.

## Status 2026-12-18 (v0.2.0 code, NOT packaged yet)

Implemented in C++ (procedural, original, no copied assets):
- Kandirpar main road: footpath, black/white kerb, median hedge + railing,
  কুমিল্লা / CUMILLA gate, shops (OPPO, SAMSUNG, Raymond, TEA STALL,
  PHARMACY...), heritage billboard, fruit cart, trees, lamps, wires.
- Real winding (aka-baka) road network from OpenStreetMap
  (Content/Data/cumilla-osm.json, (c) OpenStreetMap contributors, ODbL):
  93 roads / 1050 segments, 650 building footprints, Dharmasagar + ponds,
  instanced for Mali GPUs. Scale 40 cm per real metre.
- Minimap draws the real OSM roads and the gold route Kandirpar ->
  Circuit House (shortest path over the OSM graph, 1.84 km real);
  traffic (sedan, green CNG, red bus, motorcycle, rickshaw) drives that
  winding route. Panjabi pedestrians walk the footpaths.
- Cumilla Stadium by Dharmasagar: grass field, track, stepped gallery,
  4 floodlight pylons, কুমিল্লা স্টেডিয়াম / CUMILLA STADIUM sign.
- Hero: black hoodie with white X on back, black cargo, white sneakers.
- HUD (no emoji): YASIN Lv.1, $2,500, wanted stars, mission + distance,
  minimap, analog joystick, drag camera, JUMP/SPRINT/CROUCH/PUNCH, pause.
  Keyboard WASD/Shift/Space/C/F also works. Mission pays +$500 at
  Circuit House.
- Android config: package com.xeno.cumillacity.unreal, version 0.2.0,
  arm64, landscape, Low renderer preset (no Lumen/virtual shadows).

Added 2026-12-18 (slow gradual step):
- Hero retexture: Tools/retexture_hero.py paints the CC0 hero body
  texture into the XENO look (black hoodie, white X on back, black
  cargo, white sneakers, warmer skin) ->
  Content/Models/Textures/T_Hero_XenoHoodie_BaseColor.png (1024px)
  with front/back previews. Import as body base colour in editor.
- NPC variety: Source/CumillaCity/CumillaNPC.h style table (panjabi,
  shopkeeper, fruit vendor, rickshawala, woman sari/burqa colours,
  student+backpack) driving 24 walking + 4 stationary street people.
- Compile-risk fixes by review: dynamic materials moved out of the
  character constructor into BeginPlay, keyboard sprint no longer
  sticks on, mid-file includes moved to top, null guards in Mat/Sign.

Placeholder / not done: all geometry is basic-shape procedural (stylized,
NOT photorealistic). Photorealism needs original GLB models, photo PBR
textures, skeletal characters/animation, interiors and audio. Bangla sign
text needs a Bengali font asset imported in the editor. No map .umap yet:
the world builds itself in C++ at BeginPlay, so an empty map named
/Game/Maps/CumillaCity is enough for the first package.

## Why no APK from the Muse workspace (checked 2026-12-18)

- UPDATE 2026-12-18 later: the owner's Epic account (SwiftCookie9835)
  is now linked to GitHub mrxman9495-ctrl, the @EpicGames org invite was
  accepted, and EpicGames/UnrealEngine API access verifies 200 (branch
  5.4 exists; repo size ~40.5 GB). The Linux precompiled build
  (~25 GB zip, ~43 GB uncompressed) still needs an interactive Epic
  sign-in session to download, which this workspace does not have, and
  cloning+building the 40.5 GB source here is not feasible either.
- This workspace: 7.8 GiB RAM total, 4 cores, no GPU, 126 GB free disk.
  Epic's Linux minimum is 32 GB RAM + RTX-class GPU. Even with the engine
  downloaded, editor cook/shader compile + Android packaging would run
  out of memory here.

## Routes to a real APK

1. Epic<->GitHub linking is DONE (2026-12-18). Next, either:
   a. a cloud/remote build machine with 32 GB+ RAM and a GPU packages
      Android arm64, or
   b. a PC with Unreal 5.4 + Android SDK/NDK/JDK 17 opens this project,
      creates the empty CumillaCity map, and packages
      (Platforms -> Android -> Package Project).
2. First package checklist: import a Bengali font for signs, set
   Orientation=Landscape in Project Settings if the ini key is ignored,
   confirm Data/cumilla-osm.json is staged (already in DefaultGame.ini),
   test on Galaxy A07 + Infinix NOTE 50S before calling it working.
