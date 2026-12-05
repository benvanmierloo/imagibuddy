# Proposal

## Why

The child asked for an extra animal: a cute dragon. She showed a picture of a little red dragon with cream horns, orange-skinned wings and a cream striped belly, and named him "Draco".

## What Changes

- **A seventh animal, the dragon "draco":** a red baby dragon with cream horns, a dark red crest, side fins, orange wings, a cream striped belly and a curly tail with a spiked tip. He is a parts animal like the others: his eyes follow the finger, and he blinks, breathes, spreads his fins (the ear tic), swishes his tail to the left (the tail tic) and kicks the ball.
- **Art drawn in code:** every pose and prop is drawn by `tools/draw_dragon.py` in the pixel style of the other animals. Every pose uses one canvas, so the cut registers them exactly. The maintainer approved the poses before they went in. The beach ball is the panda's.
- **His own things:** a chili pepper as food, a toasted marshmallow on a stick as the snack, and daydreams of a smiling star, a rainbow and a crown. His world is the "dragon peaks": slate-violet rock, lavender and clear-blue skies, ember-orange sunrises and sunsets, lilac and amethyst crystal spires and little orange fire lilies. His egg is red with cream speckles.
- **Sick tints only his head:** the whole head and its fins turn a warm brown-green (the maintainer's pick), and the body stays red. The eyes stay live, as for every animal.

## Capabilities

### New Capabilities
None.

### Modified Capabilities
- `animal-parts`: "Every animal is drawn from parts" lists the dragon among the shipped animals (seven animals).

## Impact

- **Art:** `img/dragon/` (the poses; `sick_skin`, the Sick tint's cut source; `objects/`), drawn by the new `tools/draw_dragon.py`.
- **Cut:** `tools/parts/dragon.toml` (a `line` split under the chin, the fins as ears, the tail and its `tail_alt`); generated `src/art/dragon_parts.{c,h}` and `src/art/dragon_props.{c,h}`. The RAM tier fits the 72,000 B arena.
- **Firmware:** `src/species/dragon.cpp` (descriptor and biome), `EGG_DRAGON` in `src/species/egg_looks.h`, and the dragon appended to the registry. Slots are append-only, so existing saves keep their animals.
- **Simulator:** a `dragon` row in `tools/sim/app.cpp`.
- **No engine change.**
