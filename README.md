# Retrosama

An original Wii U homebrew game by Aurou, built with devkitPro, WUT and SDL2.

## Status

Playable open-world prototype (2026-12-29). You are Ninth (age 12, growing
to 16), waking in an unknown dimension. Explore a **massive open world** —
1024x1024 tiles, roughly 49,000x49,000 pixels, procedurally generated and
streamed around the camera — with a Rifter village, eight shrines of the
ancient beings First-Eighth, rift portals, corruption zones, roaming
nightmares and the Rift King's throne far to the north-east.

Battles tell you what attack to use and which enemy to use it on. In a
fight, Ninth draws unlocked weapons with his stylus: bow and arrows,
scythe, Basic Shield -> Shield of Spirits -> Shield of Sorrow, and the
Sword of Bane (the weapon that can damage the Rift King). Weapons unlock
by upgrading mastery; class rank upgrades with class points. Full canon
and open questions live in `docs/DESIGN.md`; concept art in `concept/`.

Not yet built in CI or tested on hardware/Cemu — first GitHub Actions run
is the compile verdict for the Wii U target. The game code passes a host
C++ syntax check.

## Controls

- D-pad / left stick / arrow keys / WASD — move (world) / choose (battle)
- A / Space / Enter / touch — talk, use portal/shrine, confirm attack
- Left/right in battle — choose target enemy
- X or Y / M — mastery and class menu (A upgrades class, B back)
- HOME — exit (handled by the system / SDL)

## Building

### GitHub Actions (no local toolchain needed)

Push this repo to GitHub. The workflow in `.github/workflows/build.yml`
builds inside the `devkitpro/devkitppc` container and uploads
`retrosama.wuhb` + `retrosama.rpx` as a workflow artifact.

### Locally with devkitPro

Requires devkitPro with the Wii U packages (`wiiu-dev`, `wiiu-sdl2`):

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITPPC=$DEVKITPRO/devkitPPC
export PATH="$DEVKITPPC/bin:$DEVKITPRO/tools/bin:$PATH"
/opt/devkitpro/portlibs/wiiu/bin/powerpc-eabi-cmake -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/WiiU.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Outputs `build/retrosama.rpx` and `build/retrosama.wuhb`.

## Running

- **Real Wii U (Aroma):** copy `retrosama.wuhb` to
  `sd:/wiiu/apps/retrosama/retrosama.wuhb` on the SD card. It appears on
  the Wii U Menu.
- **Cemu:** File → Load, then pick `retrosama.wuhb` (or the `.rpx`).

## Layout

- `src/main.cpp` — the whole game: open world, battle, mastery/class
- `docs/DESIGN.md` — canon lore, systems and open questions
- `concept/` — concept gameplay mockups
- `content/` — game assets, bundled into the `.wuhb` (mounted at `/vol/content`)
- `meta/` — icon and splash images for the Wii U Menu
- `.github/workflows/build.yml` — CI build producing the `.wuhb`/`.rpx`
