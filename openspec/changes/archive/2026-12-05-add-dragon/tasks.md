# Tasks

One story: the dragon. `bun native` must stay green.

## 1. The dragon "draco"

- [x] 1.1 Draw the poses and props in code (`tools/draw_dragon.py` → `img/dragon/`). The maintainer approves the look (Sick: a head-only tint).
- [x] 1.2 Cut config `tools/parts/dragon.toml`; `bun run cutparts dragon`; check `img/dragon/.parts/` (recomposite, bob, tic, kick bobs). The RAM tier fits the arena.
- [x] 1.3 Descriptor `src/species/dragon.cpp` (food, snack, ball, dreams, the peaks biome), `EGG_DRAGON`, and the registry entry appended.
- [x] 1.4 Simulator row; `bun run sim:shots dragon` look-check (moods, baby, gaze, blink, tics, kick, eat, daydream, picker).
- [x] 1.5 `bun native`, `bun compile`, `bun run cutparts all` (the flash total).
- [x] 1.6 (Ticked at archive on the maintainer's word; the maintainer runs this check on the device later.) Device check: hold BOOK, pick the dragon egg, then hatch and name him. Check idle, blink, eye-follow, the fin and tail tics, feeding (chili), the snack (marshmallow), the kick, sleep and day/night. Tune the anchors and the biome palette if needed.
