# MIAMI DOOM

> *Miami, 1986. You are James «Croco» Crockett — leader of a DEA anti-narcotics unit. After a corrupt senator sold your agents' list to Cartel boss Juan «El Jefe» Vasquez, you're the last one standing. You have your Snubnose, your Hardballer, and one goal: clear Miami. One level at a time.*

A full Doom-clone built from scratch in C++17 with SDL2, set in the neon-soaked world of 1986 Miami Vice.

---

## Dependencies

| Library | Version | Purpose |
|---------|---------|---------|
| SDL2 | ≥ 2.0.18 | Window, input, rendering |
| SDL2_image | ≥ 2.6.0 | PNG texture loading |
| SDL2_mixer | ≥ 2.6.0 | Music and SFX |

### Linux (Debian/Ubuntu)
```bash
sudo apt-get install libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev
```

### macOS (Homebrew)
```bash
brew install sdl2 sdl2_image sdl2_mixer
```

### Windows
Download SDL2, SDL2_image, SDL2_mixer development packages from https://libsdl.org and place in a vcpkg or system prefix.

---

## Build Instructions

```bash
# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Compile
cmake --build build --parallel

# Run (from project root so assets/ is found)
cd build && ./miami_doom
```

Debug build:
```bash
cmake -B build_debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build_debug
```

---

## Controls

| Key | Action |
|-----|--------|
| W / ↑ | Move forward |
| S / ↓ | Move backward |
| A | Strafe left |
| D | Strafe right |
| Left / Right arrow | Turn (keyboard) |
| Mouse left/right | Turn (mouse look) |
| Left mouse button / Ctrl | Shoot |
| E | Open door / Activate secret wall |
| 1–5 | Switch weapon |
| Shift | Sprint |
| Escape | Pause menu |

---

## Weapons

| Slot | Name | Notes |
|------|------|-------|
| 1 | Brass Knuckles | Melee, no ammo needed |
| 2 | .357 Snubnose | Basic pistol |
| 3 | M1911 Hardballer | Upgraded pistol, higher DPS |
| 4 | Micro Uzi | Full-auto, high rate of fire |
| 5 | Mossberg 500 | Pump shotgun, 7 pellets |

---

## Episodes

| Episode | Setting | Levels |
|---------|---------|--------|
| 1 — Little Havana | Warehouses, nightclubs, parking decks | E1M1–E1M8 |
| 2 — The Strip | Miami Beach hotels, garages | E2M1–E2M8 |
| 3 — Everglades | Factories, outdoor corridors | E3M1–E3M8 |

Boss encounters on E1M8, E2M8, E3M8.

---

## Difficulty Levels

| Name | Modifier |
|------|----------|
| Tourist | Enemies deal 50% damage |
| Cop (Normal) | Default balance |
| Detective | Enemies deal 150% damage, move faster |
| Vice Squad | Nightmare mode — full Cartel |

---

## Adding Real Assets

Place files in the appropriate `assets/` subdirectory. The game loads real files and falls back to procedurally-generated placeholders if they're missing.

- **Wall textures**: `assets/textures/wall_brick.png`, `wall_neon.png`, `wall_concrete.png`, `wall_panel.png`, `door.png` (64×64 PNG)
- **Enemy sprites**: `assets/sprites/enemy0.png` through `enemy5.png` (64×64 PNG, transparent background)
- **Weapon sprites**: `assets/sprites/weapon1.png` through `weapon5.png` (128×96 PNG)
- **Sounds**: `assets/sounds/pistol_fire.wav`, `uzi_fire.wav`, `shotgun_fire.wav`, etc. (44100 Hz WAV)
- **Music**: `assets/sounds/e1track.ogg`, `e2track.ogg`, `e3track.ogg` (looping OGG Vorbis)

---

## Credits

Engine and game logic: original code, C++17/SDL2.  
Bitmap font: derived from public-domain CP437 8×8 glyph data.  
No third-party assets are bundled — all visuals and sounds are procedurally generated placeholders until replaced with real artwork.
