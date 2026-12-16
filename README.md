# CUMILLA CITY — Unreal Engine 5

Photorealistic open-world Cumilla for Android, by XENO.

## Target
- Primary phone: Infinix NOTE 50S 5G (Dimensity 7300 Ultimate, 8GB RAM)
- Graphics presets: Low / Medium / High / Ultra / Experimental Extreme
- Asset budget approved by owner: 3-5 GB total, delivered as base game plus
  downloadable asset packs so the first install stays manageable.

## World
- Kandirpar market street (Raymond storefront, green glass tower, posters, wires)
- Dharmasagar lake and Cumilla Stadium
- Tomsom Bridge with dense colourful CNG traffic
- Mosque pond, tin-roof neighbourhoods, old shop rows
- Day/night, rain, fog, wet roads

## Characters
Skeletal-mesh outfits (original recreations from owner references):
1. Bunny Suit
2. Tattoo Street
3. White Plaid
4. Arif Casual

## Status
Project scaffold and C++ gameplay foundation created 2026-12-16.
The Godot version remains the playable build while the Unreal version is
built. Compiling/packaging requires Unreal Engine 5.4, Android SDK/NDK and
a build machine with enough RAM/storage; it cannot be packaged from the
current lightweight workspace alone.

## Build outline
1. Install Unreal Engine 5.4 and Android toolchain (SDK 34, NDK, JDK 17).
2. Generate project files and build the CumillaCity editor target.
3. Create /Game/Maps/CumillaCity and import city/character assets.
4. Package Android arm64 (AAB/APK + OBB/asset packs).
