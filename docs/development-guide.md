# Development Guide — ImagiBuddy

_Updated 2026-12-04 (every animal on the pet rig; art compiled in; `max_app_4MB.csv`)._

## Prerequisites

- **[PlatformIO](https://platformio.org/)** (`pio`).
- **[bun](https://bun.sh)** + **Python 3.12** — for the art pipeline and the command shortcuts.
- **A CYD board** (ESP32-2432S028R) + USB. Find the port with `ls /dev/cu.*usbserial*`.

One-time: `bun setup` creates `.venv/` and installs Pillow (Python 3.14 has no Pillow wheels yet, so the venv pins 3.12).

## Commands (`package.json` bun scripts)

| Command | Raw equivalent |
|---|---|
| `bun run help` | (lists these commands) |
| `bun compile` | `pio run -e esp32dev` |
| `bun upload` | `pio run -e esp32dev -t upload` |
| `bun upload:gift` | `pio run -e gift -t upload` (gift build: no `.env` credentials; `bun erase` first) |
| `bun erase` | `pio run -e esp32dev -t erase` (whole flash, NVS included) |
| `bun native` | `pio test -e native` |
| `bun monitor` | `pio device monitor -e esp32dev` |
| `bun run cleanart <name>` | `.venv/bin/python tools/clean_art.py <name>` (bg-remove + align raw art; `cleanart:revert` undoes it) |
| `bun run cutparts <name>` | `.venv/bin/python tools/cut_parts.py <name>` (rig parts, see [Cut parts](#cut-parts-rig-species)) |
| `bun run sim [-- args]` | `sh tools/sim/run.sh [args]` (build + run the [desktop simulator](#desktop-simulator)) |
| `bun run sim:shots` | `sh tools/sim/shots.sh` (headless look-check PNGs → `tools/sim/shots/`) |
| `bun run site` | `python3 tools/site/serve.py` (look at [the website](#the-website) on this computer) |
| `bun run site:build` | `python3 tools/site/build.py` (the website with the latest release → `tools/site/build/`) |
| `bun run release:files` | `pio run -e gift && python3 tools/release.py` (the two [release](#releasing-a-version) files → `.pio/release/`) |

- **Partitions:** `board_build.partitions = max_app_4MB.csv` (stock table): app 3.875 MB (0x3E0000) at `0x10000`, **no filesystem, no OTA**; NVS unchanged at `0x9000`/`0x5000`, so saves survive a partition change. The first `bun upload` after a partition change writes the new table.
- **Optimization:** built `-O2` (`build_unflags = -Os`) — LVGL's software renderer is ~25% faster than at Arduino's `-Os`.
- **`bun upload`** is the only flash step: the firmware carries every animal's parts and props as `const` images in flash (`src/art/`). There is no filesystem, `data/` folder or sprite decode. After a re-cut (`bun run cutparts`), just `bun compile` / `bun upload`.
- Port "busy or doesn't exist" ≈ board unplugged or a serial monitor holding it.

## Environments

`platformio.ini`:

| Env | Target | Compiles | Use |
|---|---|---|---|
| `esp32dev` | ESP32 | all of `src/` (+ LVGL via `include/lv_conf.h`) | build + flash (upright only; no flipped env) |
| `native` | host | `pet.cpp` + the pure `core/` files + `rig/expression.cpp` (`build_src_filter`) | unit tests, no board |
| `tools/sim` (CMake, not PlatformIO) | Mac | `src/rig/` + `src/art/*_parts.c` + LVGL 9.6.0 + SDL2 | [desktop simulator](#desktop-simulator) |

## Desktop simulator

`tools/sim/` is a Mac simulator for the pet rig (openspec `pet-parts-rig`, design D12). It compiles the **real** `src/rig/` and the generated `src/art/*_parts.c` against LVGL **9.6.0**, the same tag `platformio.ini` pins, and renders with the firmware's own `include/lv_conf.h`. So a part, expression or proportion looks the same as on the board, with no flashing.
- It does not build `main.cpp` or anything board-specific.
- It shows one species at a time: the panda by default, or `--species NAME` (any species with a generated `src/art/<species>_parts.c`; CMake defines `SIM_HAVE_<SPECIES>` per part set it finds, and a new animal also needs its `#ifdef SIM_HAVE_<SPECIES>` include and table row in `tools/sim/app.cpp`). `--list-species` prints them.
- The scene is a stub: a flat sky and ground in that species' biome DAY / NIGHT colours, with its `geom` box and horizon from `src/species/<species>.cpp` (copied into `tools/sim/app.cpp`'s species table).
- The feet stand where the firmware puts them: the part set's `box_feet` inside the species' `geom` box (the panda: (155, 191)).

One-time setup: `brew install cmake sdl2` (Homebrew's `sdl2` is sdl2-compat over SDL3, which works). The first build also needs network: CMake fetches LVGL v9.6.0 into `tools/sim/build/_deps/`.

```sh
bun run sim                 # configure (first time) + build + open the window (320x240 at 3x)
bun run sim -- --zoom 2     # smaller window
```

`bun run sim` runs `tools/sim/run.sh`, which passes every argument on to `tools/sim/build/pet_sim`, and writes the build output to stderr. You can also run the binary directly once it is built.

**Interactive:**
- The **mouse is the finger.** Move it and the eyes follow; they keep looking for ~1.5 s after it stops. Hold the button on the pet and the mouth opens; held anywhere else, it doesn't.
- Keys:

| Key | Does |
|---|---|
| `e` / `E` | next / previous emotion (all 11 from `src/pet.h`, Grumpy included) |
| `a` | away: hide / show the pet |
| `g` | baby ↔ grown-up proportions (0.6 s tween) |
| `n` | night sky on / off (scene stub only) |
| `p` | picker round-trip: scribble over the arena, re-copy the parts |
| `s` | next species (detach, re-place the feet and the scene, attach) |
| `f` / `k` / `d` | eat / kick / daydream, with a small square standing in for the bamboo / ball / bubble |
| `i` | the next idle look or tic (happy2, happy3, ears_up, tail_left, blink, happy) |
| `q` / Esc | quit |

- The terminal prints `fps` every 3 s. It counts only redrawn frames, so it reads low while the pet is idle.
- Every emotion shows its rig expression (`src/rig/expression.cpp`); `bun run sim:shots` writes `emotion_<name>.png` for each. The animations use the firmware's timing and cues: the pupils watch the prop, the mouth chomps per bite, the kick swaps in the kick bodies.

**Headless screenshots (the visual check for agents and CI):** no window. The sim renders N frames on a fake 33 ms clock with a fixed blink seed, then writes a 320x240 PNG, upscaled 3x by default. The same flags always give the same image.

```sh
bun run sim -- --shot /tmp/p.png --pointer 10,90                  # eyes look left
bun run sim -- --shot /tmp/sick.png --emotion sick                # an emotion (by name)
bun run sim -- --shot /tmp/baby.png --baby --pointer 300,120      # baby proportions, eyes right
bun run sim -- --shot /tmp/mid.png --frames 30 --toggle-at 20     # mid grown-up -> baby tween
bun run sim -- --shot /tmp/w.png --width 1.25 --stage 2           # a round kid (body width, any order with --baby / --stage)
bun run sim -- --shot /tmp/d.png --species duck --emotion sad     # another species
bun run sim -- --shot /tmp/r.png --rest feed,8                    # FEED resting, its ring a third full
bun run sim -- --list-emotions                                    # the accepted emotion names
bun run sim -- --list-species                                     # the species the sim was built with
bun run sim -- --shot /tmp/n.png --room 2 --at 21:30,2027-01-17   # that moment in Belgium: sky colours, sun or moon shape, season
bun run sim:shots                                                 # the whole set, panda -> tools/sim/shots/
bun run sim:shots duck                                            # the whole set, duck -> tools/sim/shots/duck/
bun run sim:shots all                                             # every cut species
bun run sim -- --shot /tmp/k.png --room 3                          # the real scene: the Kitchen
bun run sim -- --shot /tmp/g.png --grove-days 8 --ball --stars 4   # the Grove fully grown, four stars
bun run sim -- --shot /tmp/v.png --visitor snail --grove-days 8 --frames 150   # today's visitor, 5 s into its path
bun run sim -- --shot /tmp/m.png --meet ladybug --meet-t 2200                   # the moment with the visitor, 2.2 s after the tap: the ladybug on the pet's near side or cheek
bun run sim -- --shot /tmp/r.png --weather snow --date 12-19 --frames 150      # a snow day: flakes, the snow pile, the drifts
bun run sim:readme                                                # the README screenshots -> docs/screens/ (tools/sim/readme-shots.sh)
```

| Flag | Meaning |
|---|---|
| `--shot PATH` | headless: write the PNG here (parent folders are created) |
| `--species NAME` | the species to show (default `panda`; see `--list-species`) |
| `--emotion NAME` | happy, hungry, sad, excited, sleepy, sick, reading, thirsty, bored, dirty, grumpy |
| `--pointer X,Y` | a finger held at screen (X, Y) for the whole run (the eyes follow it) |
| `--press` | with `--pointer`: the finger is down. On the pet, the mouth opens. On the wardrobe, the keypad and the egg question it lifts after 5 frames, as they act on lift (so `--frames` 12 or more) |
| `--baby` / `--away` / `--night` | start as a baby / hidden / with the night sky |
| `--piece NAME` | the pet wears that piece (fresh-days-and-wardrobe D2), drawn by the firmware's `gift::drawPiece`: `none`, `bow`, `star`, `tiara`, `sweatband`, `nightcap`, `chef`, `flowercrown`, `partyhat`, `rainbowband`, `goldcrown`, `sunhat`, `beanie`, `bunnyears`, `headphones`, `feather`, `cherryclip` (an unknown name exits 2 and lists them). Without `--stage` it implies a grown-up; `--stage 1 --piece sunhat` is a baby in the sun hat. Wins over `--gift` |
| `--wardrobe [PAGE]`, `--milestones N`, `--ideas N`, `--practice B,P,K,S` | the wardrobe panel (fresh-days-and-wardrobe D8), built by the firmware's `ui/wardrobe`, on page PAGE (1-based, default 1), for an animal with N milestones celebrated (0..4, every piece up to it owned) and N ideas come true. The gifts follow the stage (`--stage`, default 4 = grown-up: bow, star clip and the style gift from `--gift`, default the tiara; `--gift 32` = a foodie, whose own style is that gift's); `--piece NAME` is the child's choice (`none` = "nothing"), else the newest piece is worn. `--practice` = a grown-up's care counts (D10) toward the tiara (baths), sweatband (plays), nightcap (books) and chef hat (snacks), four numbers: a count below its need (30 / 40 / 18 / 18) is that accessory's locked tile with the care's picture and a bar, a count at the need earns it (an owned piece tile), the own style's is ignored. A kid or teen shows the single "?" "dag 7" tile instead. E.g. `--room 0 --wardrobe 2 --gift 32 --practice 15,0,18,0` = a foodie with 15 baths and 18 books: the tiara half, the sweatband empty, the nightcap earned. With `--room 0` the Bedroom shows behind it and the room tabs are off, as on the board. `--pointer X,Y --press` taps a tile: an owned one goes on with its pop, a locked one wiggles. E.g. `--room 0 --wardrobe 2 --milestones 2 --ideas 9` |
| `--width F` | body width from weight (visible-weight): 0.85 = weight 10, 1.0 = as cut (weight 18..22), 1.25 = weight 40. Only the body stretches; kept through `--baby`, `--stage` and `--toggle-at` in any order. `sim:shots` writes `weight_slim.png` / `weight_round.png` |
| `--blink 0\|1\|2`, `--mouth 0\|1` | force open / half / closed eyes, or the open mouth |
| `--frames N` | frames to run before the shot (default 60, ~2 s; the first auto-blink is at 2 s) |
| `--toggle-at F` | start the baby ↔ grown-up tween at frame F |
| `--picker-at F` | do a picker round-trip at frame F |
| `--swap-at F` | do a species-swap round-trip at frame F (detach, scribble over the arena, attach again) |
| `--play eat\|kick\|dream` | start that animation at frame 0 (frame F is at (F+1)×33 ms); `dream` is the real thought bubble with the species' daydream `--dream N` (default 0) |
| `--wish food\|drink\|play\|clean\|meds\|plug\|idea:NAME` | the real thought bubble with that wish's picture (the species' food, or a 40 px wish icon), or the battery's plug, or today's idea (fresh-days-and-wardrobe D5) with its idea mark in the cloud's corner, from the firmware's `anim::ideaPicture`: `idea:pond`, `idea:swing`, `idea:treehouse`, `idea:book`, `idea:catch`, `idea:memory`, `idea:bath`, `idea:cuddle` |
| `--dream daydream\|idea:NAME\|visitor:NAME` | the morning dream (fresh-days-and-wardrobe D6) in the real thought bubble, 5 s, with the purple "z" dream mark in the cloud's corner: yesterday's idea picture (`idea:swing` .. `idea:cuddle`, as `--wish idea:NAME`), a visitor's icon (`visitor:butterfly` .. `visitor:frog`, 26-32 px) or the species' daydream (`daydream`, the picture `--dream N` names; a number keeps its `--play dream` meaning) |
| `--idle POSE` | play an idle look / tic by pose name (unknown names are ignored) |
| `--rest feed\|drink,STEP` | that care button is resting (need-pacing): greyed out, its coloured ring filled to STEP × 15° (0..24; 24 = normal). Repeatable (both), e.g. `--rest feed,8 --rest drink,20` |
| `--scene`, `--room N`, `--grove-days N`, `--ball` | the firmware's real scene instead of the flat sky + ground stub: `ui::buildScene`'s biome, the five room tiles (indoor backdrops, arrow tabs, dots) and the pet on the overlay. `--room` shows that room (0 Bedroom, 1 Bathroom, 2 Grove (the default), 3 Kitchen, 4 Games corner) and its bar; `--grove-days` draws the unlocks for that many good-care days; `--ball` puts the kick ball in the grass. Each one implies `--scene`. A bath, bedtime, a game or the egg hides the tabs, as on the board |
| `--visitor NAME` | today's visitor in the Grove (fresh-days-and-wardrobe D7), the firmware's `ui/visitor` on its `core/critter` path at the shot's time (`--frames`): `butterfly`, `ladybug`, `snail`, `bird`, `hedgehog`, `frog` (an unknown name exits 2); implies `--scene`, any species (the biome's mask only governs picking). `--pointer X,Y --press` on it goes through LVGL and the grove's press handler (`[grove] press visitor`, also over a flower or the ball), and it plays its move with hearts at the pet's head, as `onVisitorTap` (the first-tap save, the goodbye and the pet's gaze are main's, not the sim's) |
| `--meet KIND --meet-t MS` | the moment with the day's visitor (visitors-stay-and-play D3, D4, D6), both halves of the firmware's own code: `KIND` as `--visitor`, which it implies (with `--scene`; an unknown name exits 2; headless only, so with `--shot`). The visitor wanders for 1 s, then the sim does what `onVisitorTap` does for a free pet, all on the one fake clock: `play::visitReach` toward the visitor's middle, the pet's grove visit (`play::visitPose`, the pet's eyes on the visitor from 750 to 2250 ms, its hearts at the arrive cue), and `visitor_view::startMoment` with the anchor worked out from the pet's drawn box and head, so the visitor shows on its front twin (`buildFront`, in front of the pet) for `critter::meet`, then `critter::rejoin` (from 2250 ms, back on its wander and the critter layer at about 2850 ms). The shot is the frame `MS` after the tap (default 1500, the middle of the play window 750..2250; `--frames` is ignored; `--meet-t` without `--meet` exits 2). Look at 1500 for the middle of its part and at 2200 for where it ends up (the ladybug on the body's near side, or the near cheek of a big head such as the grown panda's, never over the face; the butterfly on the far ear, beside the top corner of a small head). Logs `[sim] meet <kind> at T ms: reach +N (pet box x a-b)`, the `[today] visitor <kind> moment ...` lines of the `~6` entry below, and last `[sim] meet <kind> at t=MS ms: visitor shown at X,Y (middle); pet head X,Y half W` (the numbers behind the PNG). Combine with `--species`, `--stage` and `--width` for the narrowest pet (`--species flamingo --stage 1 --width 0.85`: a 24 px head, a 57 px box) and the widest (`--stage 4 --width 1.25`: a 187 px box). `bun run sim:shots` writes `meet_<kind>.png` for all six kinds at 1500 (for every species with `all`), `meet_ladybug_arrive` (750), `_perch` (2200), `_rejoin` (2500), `meet_butterfly_perch`, `meet_frog_leap` (1100), and for the panda run the ladybug and the butterfly on the narrowest and widest pets (`meet_<kind>_narrow_<ms>.png`, `_wide_`). A press (`--pointer X,Y --press`) still plays only the visitor's move, as when the pet can't come |
| `--weather rain\|wind\|snow` | the day's weather in the Grove (fresh-days-and-wardrobe D7), main's `ui::setWeather`: `rain` = falling drops and the puddle, `wind` = leaves blown across the scene and the grass swaying twice as far, `snow` = falling flakes and the snow pile (the sim does not resolve wet: add `--date 12-19` for the winter drifts); in place of the season's drift; implies `--scene`. Drops and leaves need about 70 / 110 frames to fill in. `--pointer 259,176 --press` on the puddle or pile goes through the grove's press handler (`[grove] press puddle`) and ripples or puffs it with a few drops or flakes (the sim plays no visit) |
| `--cover clear\|few\|overcast`, `--rainbow`, `--puddle puddle\|pile` | a forecast's sky and ground (real-weather D9): `clear` = no clouds, `few` = the drifting clouds, `overcast` = the grey sky with its cloud bank, no sun, moon or stars, and a grey window indoors. `--rainbow` stands behind the horizon. `--puddle` lies there without drops or flakes. All combine with `--weather`, `--at` and `--room` |
| `--thought beanie\|sunhat\|snow` | a weather thought in the real thought bubble (real-weather D11): the piece drawn as it is worn, or the snow cloud with the dream mark |
| `--page N` / `--stars COUNT [--star-sparkle]` | the room bar's page (0 Bedroom, 1 Bathroom, 2 Grove, 3 Kitchen (default), 4 Games corner, 5 Grove away; `--not-now ID` pales a button by its `ui::Btn` id, e.g. 12 = the wardrobe); on the Grove page, today's star count (COUNT gold stars from the left, 6 or more = a full bar) and the newest gold star twinkling |
| `--picker-badges [all]` | the picker with each tile's badge (every-animal-alive D9), through `ui/pickerbadge`, the firmware's own call: four hatched tiles with food, moon, house and none (the first one ringed as the active animal), the rest eggs with none. `all` = eight hatched tiles with every badge kind and one none (the last tile, the panda again, is unringed). `sim:shots` writes `picker_badges.png` / `picker_badges_all.png` |
| `--picker-battery MV [more]` | the picker as the firmware lays it out (title, tile grid, bottom row) with the battery icon (battery-awareness D4), through `ui/pickerbattery` and `battery::iconSteps` / `iconTone`, the firmware's own calls, for a cell at MV millivolts: 3900 is green with 3 steps, 3655 red with 1, 0 no cell, so no icon. `more` adds the "more" button (the widest row, 290 px; the firmware shows it past eight animals, so seven animals give a 200 px row). The sim cannot run `buildPicker`, so the row is a copy with the same widths. Prints the row's pixel width. `sim:shots` writes `picker_battery_ok.png` / `_low.png` / `_none.png` / `_ok_more.png` |
| `--egg WARMTH [--egg-back]` | the egg screen at that warmth (0..100, cracks at 33 / 66 / 90); `--egg-back` with its back arrow (safer-choices D5) |
| `--egg-ask` | the picker's question before an egg, laid out as `buildPicker` does, with the firmware's `question::row` (safer-choices D4) |
| `--namepad [TEXT] [--accents] [--rename] [--ask]` | the naming keypad, typed so far TEXT; the accent pad; with the back arrow of a rename; with OK pressed, the question "Heet ik TEXT?" (safer-choices D6, D7) |
| `--animals-dot` | the animals button's marker dot (`actionbar::setMarker(true)`) on the Grove's bar; implies `--scene`. `--page 5 --away` shows it on the away page. `sim:shots` writes `animals_dot.png` / `animals_dot_away.png` |
| `--date M-D` | the date the firmware would read from the clock: shows that day's season / special-day decor and greeting |
| `--birthday M-D`, `--child NAME`, `--lang nl\|en` | the birthday (set before `--date`), the name for the birthday banner, the UI language |
| `--in-ram 0\|1` | copy the RAM tier into a 72,000 B arena (default 1), or draw everything from the const data |
| `--scale S` | PNG upscale (default 3) |
| `--aa 0\|1` | bilinear scaling of scaled parts |
| `--bench` | redraw the pet box every frame and print ms/frame (Mac numbers: only ratios mean anything) |

- **Exit status:** 0 ok; 1 if the attach or the PNG write failed; 2 for an unknown flag, emotion or species.
- **Check stdout for `[rig] arena too small`:** the rig then draws that species from flash (the RAM tier passed `arena_bytes` or the rig's 16 RAM-part limit, `PetRig::MAX_RAM_PARTS`).
- **Look at the PNGs.** Open them, or Read them as an agent; the exit status only proves the sim ran.
- **AddressSanitizer build** (checks the arena copy):

  ```sh
  cmake -S tools/sim -B /tmp/sim-asan -DSIM_ASAN=ON -DCMAKE_BUILD_TYPE=Debug && cmake --build /tmp/sim-asan -j
  ```

## Configuration (`.env`, a developer seed)

The pet's Wi-Fi, location and name are set by the grown-up in setup mode (the phone page), not at
build time. A gitignored `.env` is only a **developer seed**, injected as `SEED_*` build flags by
`tools/load_env.py`:

```ini
WIFI_SSID="Your Network"
WIFI_PW="your-password"
LAT=50.85
LON=4.35
TZ=CET-1CEST,M3.5.0,M10.5.0/3
# optional: CHILD_NAME=Chloe  BIRTHDAY=2015-06-21  LANG=nl
SETUP_SKIP=1
```

- With `SETUP_SKIP=1` and no stored settings, the firmware writes the seed as complete settings and
  boots straight into the pet. Without it, a fresh board opens first-time setup.
- A factory reset on a `SETUP_SKIP` dev build re-seeds on the next boot. To rehearse the real flow use the gift build.
- `env:gift` ignores `.env` entirely (the build log says so), so no credentials end up in the binary.
- Gifting: `bun erase` (whole flash, NVS included), then `bun upload:gift`. The device opens first-time setup with empty fields.
- NVS is **not encrypted**: the stored Wi-Fi password is readable from a flash dump.
- **BOOT button (GPIO0)**, read only after boot: hold 3 s and release = grown-ups' settings (pet mode); hold 10 s =
  the erase screen, then hold the red button 3 s = factory reset (`nvs_flash_erase()` + restart; settings, pets and
  progress). Never hold BOOT while switching on or pressing EN: that enters the ROM download mode (a normal restart fixes it).
- **Birthday and seasons:** the birthday and the child's name are entered in setup mode and read through
  `settings::birthday()` / `settings::childName()` (`CARE_BIRTHDAY_MONTH/DAY` in `include/care_config.h` is only
  the fallback, 0 = none by default: without a stored birthday there is no birthday decor). Seasons, Halloween, Christmas and the birthday decor come from the
  clock, so a boot **without Wi-Fi shows none** (the date is unknown). With `-DDEBUG_KEYS`, serial `J` cycles
  date overrides; in the simulator use `--date M-D [--birthday M-D --child NAME]`.
- The settings page has the same factory reset (type WISSEN/ERASE) in settings mode.

## Art pipeline

Source art is **transparent-background**, in per-species folders:

```
img/<species>/*.png          poses (one canvas size per animal) -> parts, via tools/parts/<species>.toml
img/<species>/objects/*.png  props: food (40 px), snack (32 px), beach_ball (80 px), dream1..N (64 px)
```

`bun run cleanart <species>` (`tools/clean_art.py`) comes first: it floods the background from the border (including ChatGPT's fake checkerboard), aligns the body poses to a reference, backs the originals up to `img/<species>/.backups/` (`bun run cleanart:revert <species>` restores them), and pads frames to a common size. Re-run it after adding a pose. Then `bun run cutparts <species>` turns the clean poses into compiled-in parts and props.

Draw new art to [`part-friendly-art.md`](./part-friendly-art.md): one canvas for every pose, pupils with room to travel, a clear chin/neck line, separable ears and tail, at most 16 flat colours.

### Cut parts (rig species)

Every animal is drawn by the pet rig (`src/rig/`) from separate parts, cut from its `img/<species>/` poses and **compiled into the firmware** as `const` LVGL RGB565A8 images in flash.

```sh
bun run cutparts panda                      # cut + write src/art/panda_parts.{c,h} and previews
bun run cutparts panda --dry-run            # print the table only
bun run cutparts panda --register kick1     # print how a pose aligns to the reference
bun run cutparts all                        # every tools/parts/*.toml, then the grand total vs the app budget
cp tools/parts/panda.toml /tmp/x.toml && bun run cutparts panda --config /tmp/x.toml --dry-run   # try a scratch copy
```

- **Writes:**
  - `src/art/<species>_parts.{c,h}`: the generated `const PartSet <SPECIES>_PARTSET` plus the image data. Never edit these by hand; commit them.
  - `src/art/<species>_props.{c,h}` when the config has `[[prop]]` entries: one `const lv_image_dsc_t <SPECIES>_PROP_<ROLE>` per prop, plus `<SPECIES>_PROP_DREAMS[]` / `<SPECIES>_PROP_DREAM_N`. Unreferenced props are dropped by the linker, so they cost no flash until a descriptor uses them. The firmware sizes are food 40, snack 32, ball 80 (copied into the 80×80 ball buffer), dreams 64.
  - `img/<species>/.parts/`: one preview PNG per part, plus `_recomposite.png` (the parts put back together, resting appendages included) next to `_reference.png` (the voted `happy`). Also `_bob.png` (the rest pose with the head 2 px up, for a `line`/`neck` split or resting appendages), `_tic.png` (every appendage at its tic offset), and `prop_<role>.png` (4x). This folder is gitignored.
- **Prints:**
  - each pose's alignment to the reference (shift, scale and a % score);
  - per part: its rectangle, bytes and tier (RAM or flash);
  - the RAM-tier total against the arena, the pupil look ranges, the feet and neck anchors, and the recomposite pixel diff;
  - per appendage: at rest or tic only, and its tic offset with the overlap it was measured at;
  - per prop: its size and bytes;
  - with `all`: per species RAM tier, parts, props and flash, the grand total, and the share of `APP_BUDGET`. `APP_BUDGET` is the app partition (from `platformio.ini`'s `board_build.partitions`) minus the firmware without art (`.pio/build/esp32dev/firmware.bin` minus the part sets and props the species descriptors link). Over 85% prints a warning. Without a build it falls back to the whole app partition.
- **Fails, writing nothing,** when:
  - a base role is missing (body, head, pupil L/R, closed L/R, mouth_smile, mouth_open);
  - a selector finds no pixels;
  - the RAM-tier parts exceed `arena_bytes`.
- **Deterministic:** a re-run on unchanged art leaves the generated files byte-identical.
- After a re-cut, `bun compile` / `bun upload` (or rebuild the simulator).

**The cut config** is `tools/parts/<species>.toml`. See `tools/parts/panda.toml` for a commented example.

| Key | Meaning |
|---|---|
| `species`, `reference` | species name; the pose every other pose is aligned to and the base is cut from (`happy`) |
| `target_h`, `source_h` | grown-up height in device px, and the reference height it maps from (default: the reference's opaque rows) |
| `arena_bytes` | RAM-tier budget (the 72,000 B pose buffer). RAM parts count padded to 4 B, as the rig copies them |
| `palette_sources` | poses whose colours make the palette every part snaps to. Default: every pose used |
| `palette_extra` | poses that only ADD the colours they bring (each judged on its own pixel count, so a small sweat drop or a book isn't drowned out); the base palette keeps its colours |
| `box_feet` | where the feet stand inside the species' footprint box (geom w×h, device px). Default: bottom-centre |
| `diff_tol` | how far apart two palette colours must be to count as "different" for `region`/`overlay` (sum of \|dR\|+\|dG\|+\|dB\|, default 48) |
| `sources` | a table renaming pose names to files, e.g. `[sources]` `closed = "blink2"`: every `source`, `tic_source`, `reference` and palette entry named `closed` loads `img/<species>/blink2.png` |
| `register` | a table fixing a pose's alignment instead of the head-window search: `[register]` `sleepy = [dx, dy]` (or `[scale, dx, dy]`), source px. For a pose whose head is drawn elsewhere (the duck's slumped sleepy head under its cap); the cut prints it as "fixed by [register]" |
| `canvas_pad` | `[right, bottom]` transparent px added to every pose before cutting, so a registered pose that reaches past the reference canvas (the giraffe's kick2 leg) isn't clipped. Right/bottom only, so every coordinate in the config stays valid |
| `leanPx` | head lean toward the gaze, ±px (default 0 = the rig's 2). Raise it (e.g. 3) for animals whose pupils barely move (flamingo, giraffe) |
| `sick` | `"overlay"` (default: the `sick_face` part shows) or `"recolor"`: Sick tints the body, head and appendage slots with `sick_colour` (RGB, default `[96, 200, 72]`) at `sick_opa` (1..255, default 90 ≈ 35%). Written to `PartSet.sickRecolor` |
| `[base]` | head/body split on the reference. `split` picks how (below). For `outline` (the default): `face_seed`, `face_select`, `outline_select`, `ring_px`, `ears_max_y`, `shoulder_y`, `body_top_y`, `neck_top_y`, `neck_inset`, `neck_colour`, `outline_colour`. The neck fill is hidden behind the head, but the rig widens the body (up to 1.25, visible weight) and not the head: keep `neck_inset` large enough that the fill, stretched, stays inside the head's lower silhouette (else dark wedges show beside the chin), and `neck_top_y` no higher than the fill needs (about 10 device px above the chin's lowest row) |
| `[base]` `split = "line"` | one-blob animals (groundhog, duck): `line = [[x, y], ...]`, a polyline in source px (held flat past its ends); opaque pixels above it are head. `overlap_px` (device px, default 3): the body continues that far up behind the head, each body column's top pixel repeated, so a bob never shows a gap. Optional `overlap_colour` (RGB) recolours the band's inside; the band's left/right edge pixels keep the repeated outline. Optional `overlap_stretch` (the widest body the rig draws, `1.25`) with `overlap_min_px` (default 3, the excited hop): past that many rows a column's band stops where its stretched position would no longer sit under the head, so a widened body shows no shelf beside the chin (absent = every column gets the full `overlap_px`, as before). Optional `face_seed`/`face_select` make the `face` mask (default: the filled head) |
| `[base]` `split = "neck"` | long necks (giraffe, flamingo): head = every opaque pixel above the narrowest silhouette row inside `neck_box = [x0, y0, x1, y1]` (topmost on a tie), or above `neck_y` if given. The neck stays in the body and continues `overlap_px` up under the jaw like `line`. `body_boxes = [[...]]` force pixels above the cut to the body |
| `[[base.paint]]` | a feature painted out of the head: `mask`, `dilate`, `clip`, `colour` (RGB or `"patch"`) |
| `[masks.<name>]` | a helper mask (not a part), same keys as a `feature` part. `face` is built in |
| `[patch_colour]` | which masks give the eye-patch colour (`masks`, `exclude`, `exclude_dilate`) |
| `[[part]]` | one part: `role` (a `PartRole` from `src/rig/part_role.h`, lower case), `method`, `source`, `ram`, optional `attach` (`head`/`body`) and `nudge = [dx, dy]` |
| `[[prop]]` | one prop: `role` (`food`, `snack`, `ball` or `dream1`..`dream9`), `source` (a file stem in `img/<species>/objects/`; default the role, `beach_ball` for `ball`), `size` (px, or `[w, h]`: the uncropped output box), optional `margin` (px kept clear, default 2) and `keep_largest`. The firmware sizes are food 40, snack 32, ball 80 (copied into the 80×80 ball buffer), dreams 64. `tools/pixel_props.py` draws the snacks and the giraffe's acacia in code (`--preview out.png` to look) |

Part methods:
- **`base`** makes `body` and `head` from the reference pose.
- **`feature`** makes one connected feature. It takes the source pixels inside `box` (and inside the `within` mask, grown by `within_dilate`) that match `select`, floods them from a `seed` pixel, and optionally fills holes (`fill_holes`).
- **`variant_body`** makes the body of another pose (e.g. a kick): its opaque pixels minus the reference head, plus the base split's neck fill and shoulder outline (so a head bob mid-kick shows no gap). The cut writes `.parts/_<role>_bob.png`: that body under the base head bobbed 2 px up.
- **`region`** makes a drawn-in eye set: the source inside the `within` mask grown by `within_dilate` (∩ `box`), plus whatever differs from the reference inside the `extra` boxes (e.g. a worried brow), minus `exclude` boxes. It covers the base eye patch completely, so the head's painted-out patch never shows through.
- **`overlay`** makes what a pose adds over the reference (sweat, sick tint, dirt, a fly, a book, sleep gear, a tail): the pixels that differ from the reference inside `box` (and `within`), minus `exclude` boxes, plus everything opaque inside `solid` boxes. Blobs without a `min_thick`×`min_thick` square (default 2: the 1-px slivers where two poses' outlines differ) or under `min_blob` px (default 3) are dropped; `keep_largest` keeps one blob. `attach` defaults to `head`.
- **`appendage`** makes an ear, a head crest or a tail (roles `ear_l`, `ear_r`, `crest`, `tail`, `tail_alt`): the source's opaque pixels inside `box`, minus `exclude` boxes, optionally ∩ `select` and flooded from `seed`; one blob unless `keep_largest = false`. `attach` defaults to `head` (use `body` for a tail).
  - **Cut from the reference** (no `source`, or `source` = the reference): the part is drawn **at rest** (`PartDef.atRest`) and is taken out of its parent (head or body). The parent keeps `join_px` device px (default 3) of the cut so a moved appendage never shows a hole: `join_fill = "source"` (default) keeps the appendage's own pixels there, so the rest pose is unchanged; `"parent"` grows the parent's neighbouring colours into it instead.
  - **Cut from another pose** (e.g. a crest that only shows in `ears_up`, or the `tail_left` tail as `tail_alt`): only what that pose adds over the reference (`diff = false` takes every opaque pixel in the box); `min_thick`/`min_blob` as for `overlay`. It is shown only by its tic.
  - **Tic offset:** `tic_source` (e.g. `ears_up`) measures where the appendage sits in that pose: the shift (±10 device px) with the best overlap against what the pose has near the box outside the resting head and body. Under 30% overlap it stays (0, 0) (the rig then lifts ears 2 px / flicks a tail 2 px). `tic = [dx, dy]` sets it by hand. Written to `PartDef.ticDx/ticDy`.
- Differences are judged after the downscale, between palette colours more than `diff_tol` apart, so near-twin colours don't count.
- Props use the same majority-vote downscale with **their own** palette (the parts palette is untouched), hard alpha, centred in the uncropped box.

How the rig uses the appendage parts (`src/rig/pet_rig.cpp`):
- **Ear tic** (`ears_up` then `ears_down`): resting ears and crest move to their tic offset and settle back; a tic-only crest shows meanwhile. A set with no ears or crest does the small head hop instead.
- **Tail tic** (`tail_left`): shows `tail_alt` in place of `tail` if the set has it; else a resting tail flicks by its tic offset; else a tic-only `tail` (the panda's `tail_left` overlay) shows. A kick body carries its own tail, so a resting or alternative tail hides during the kick.
- Draw order, back to front: tail, body, …, ears, crest, head. Sick with `sickRecolor` tints the tail, body, ear, crest and head slots.

Notes on the coordinates and selectors:
- Boxes, seeds and y-lines are **source px on the reference canvas**. That works because every pose is registered (aligned) to the reference first:
  - **same canvas:** an integer translation found by FFT cross-correlation of the head window (silhouette plus dark features);
  - **another canvas** (the 1254x1254 `kick*` poses): a scale search, then the translation.
- `nudge` is in **device px**. Use it when the drawing itself differs, not the alignment. For example, the panda's open mouth comes from `excited`, whose nose is drawn higher than `happy`'s, so it is nudged down 4 px.
- Selectors are numpy expressions over the registered source: `R`, `G`, `B`, `A` (0..255) and `L` (the mean of R, G, B), combined with `&`, `|`, `~` and comparisons. Example: `"(L < 100) | (G < 165)"`.

## Adding an animal

Data + art only — no engine changes. Full human steps: the **Adding an animal** section in the top-level [README](../README.md#adding-an-animal). Using an AI agent: [`adding-an-animal-agent.md`](adding-an-animal-agent.md) (the playbook — encodes invariants, the food+biome rule, and the ask-the-human-for-a-name step). Flow: drop `img/<name>/` art (see [`part-friendly-art.md`](part-friendly-art.md)) → `bun run cleanart <name>` (bg-remove + align; re-runnable after adding one pose) → copy the nearest `tools/parts/<sp>.toml` to `tools/parts/<name>.toml` → `bun run cutparts <name>` → `bun run sim:shots <name>` (look at the PNGs) → add `src/species/<name>.cpp` (copy `panda.cpp`; give it its own food + biome) → register in `registry.cpp` → `bun native && bun compile` → `bun upload`.

## Testing

- **The pure core is the tested surface** — Unity tests (`test/test_*`: pet, sky, care, life, text, the rig's expression table, …) cover decay/clamp/poop/emotion/night/load, the solar/phase math and more. They run on `native` (no hardware includes) — keep it that way.
- **The rig and the generated parts are look-checked on the desktop simulator** (`bun run sim:shots`), no board needed.
- `render`/`anim`/`species`/`io`/`main` are hardware-bound; verify by flashing + watching the device and the serial traces (`[daynight]`, `[save]`, `[swap]`, `[rig]`, `[heap]`).
- The Epic 1 behavior-neutral A/B baseline lives in `openspec/changes/archive/2026-07-01-swappable-animals/baseline.md` — a good on-device checklist after render changes.

## Releasing a version

The version number lives in one place: `FW_VERSION` in `src/core/version.h` (three parts, each at most 3 digits). The
setup page shows it, and the device compares the published version with it. A published GitHub release is what the
website and the devices follow; nothing else has to be edited.

1. Raise `FW_VERSION`, commit, push, and push the tag:
   `git tag vX.Y.Z && git push origin vX.Y.Z`. Only such a tag starts a release build.
2. `.github/workflows/release.yml` checks that the tag is `FW_VERSION`, runs the host tests, makes the gift build and
   creates a **draft** release with both files, their SHA-256s and a start for the notes
   (`tools/release-notes.md`). If something fails there is no draft.
3. Download the draft's files and test them on a real board, both ways: the full image, and the update over the previous
   version with pets on it. Replace every TODO in the notes.
4. Push `main`, because the website is built from it, not from the tag. Then press **Publish**, as a normal release (not a pre-release) and with "Set as the latest release" on. This starts
   `pages.yml`, which puts the new version, installer files and `version.txt` online together. After a few minutes, check
   the top line of <https://benvanmierloo.github.io/imagibuddy/>. From the next night on, devices with a lower version show
   the dot on the picker's gear and the line on the settings page.

**Something wrong before publishing?** Delete the draft and the tag (`git push --delete origin vX.Y.Z`,
`git tag -d vX.Y.Z`), fix it, and tag again. The workflow never replaces a draft or a published release by itself.

**Taking back a published release:**

1. On GitHub, edit the release and tick "Set as a pre-release". The release before it becomes the latest again, the
   site is published with that one, and devices that hadn't updated yet lose the notice at their next nightly check.
2. Check the top line of the page. If it still shows the bad version, tick "Set as the latest release" on the release
   before it, and run `pages.yml` by hand (Actions, pages, Run workflow).
3. A device that already has the bad version stays on it until a higher number is out. So fix the problem and release it under a new,
   higher number. Never use a number twice.

**What stops a release or a deploy:** a tag that isn't `FW_VERSION`, a failed test, a file that is missing or not the one
GitHub has, an update that isn't the firmware in the full image, firmware that names another version, and another partition table
(the installer's update refuses a board with a different table, so no existing device could be updated). A stopped
deploy leaves the site as it was. The checks are in `tools/release.py` and `tools/site/build.py`.

**Try it locally:** `bun run release:files` makes the same files in `.pio/release/`. The platform and libraries are pinned to exact
versions in `platformio.ini`, and PlatformIO itself in `release.yml`: raise those together with what you have installed.

Both addresses (the page and `version.txt`) are compiled into gifted devices: never rename the repo or move these files.

## The website

`site/` is the public page at <https://benvanmierloo.github.io/imagibuddy/>: plain HTML, CSS and JavaScript, with
nothing loaded from other sites. It goes online when a release is published, taken back or edited, with `site/` as it is on `main` and the latest published
release (`.github/workflows/pages.yml`; repo settings: Pages, source "GitHub Actions"). A push changes nothing online, so new
texts can wait on `main` for their release. For a fix that can't wait, run `pages.yml` by hand (Actions, pages, Run
workflow): that puts everything in `site/` on `main` online, texts about unreleased features too.

- **Locally:** `bun run site` serves `site/` as it is now. `bun run site:build` makes the site as it is published in
  `tools/site/build/` (not committed): it fills in `{{version}}` in the page and adds `version.txt`, `firmware.json` and
  the release's files. After that, the local page has that version and a working installer; without it, the version is `FW_VERSION`.
- **Pictures** (`site/img/`, `site/pets.js`) are generated by `tools/site/build_assets.py` from the simulator, never drawn
  by hand: `bun run site:assets` for all of them, or name steps (`bun run site:assets screens`). Re-run it after a UI or
  art change and look at the page.
- **Installer** (`site/install.js`): puts the latest release on a board over USB from Chrome or Edge on a computer, with
  esptool-js (`site/vendor/esptool.js`, the npm package's `bundle.js`, 0.7.1). "New board" erases everything and writes the
  full image at `0x0`. "Update" writes only the app at `0x10000`, never erases, and refuses a board without ImagiBuddy's
  partition table. A browser can't fetch a GitHub release from another site, so the site gets its own copy of the
  two files. To try it locally: `bun run site:build`, then `bun run site`.
- **Language:** English unless the visitor picks NL, which the browser remembers.
- **Texts** are in `site/index.html` in both languages, side by side; the animals' and the grove's are in `site/site.js`.
  They repeat rules and numbers from the README, so a rule change may need a line here too.
- **Font:** `sh tools/site/font.sh` rebuilds `site/fonts/fredoka.woff2` (needs network and `uv`; only when the page needs
  a character it doesn't have yet).
- The update note at the top of the page and `version.txt` serve gifted devices: see "Releasing a version".

## Conventions

- One-way layer deps: `main → {render, anim, species, core} → hardware`. `core`/`species` are hardware-free.
- Everything species-specific (paths, geometry, anchors, palette, anims, food) lives **only** in the `Species` descriptor — no giraffe-isms in render/anim/main.
- LVGL is the only renderer: only the flush in `render/display.cpp` writes to the panel. The scene is an object tree created once at boot (`ui::buildScene`, `anim::buildForeground`, `ui::buildControls`); afterwards objects are only moved/shown/hidden/invalidated.
- Custom draw callbacks use the `draw::` helpers (`render/draw.h`), which cull against the clip area — keep procedural art cheap.
- Heap is tight (no PSRAM): no per-frame or per-animation big mallocs. Watch the `[heap]` serial lines; an LVGL assert logs `[lv-assert]` and restarts.
- Constants are `static constexpr`/`static const` with an inline rationale; comments explain **why**.

## Debug builds

`PLATFORMIO_BUILD_FLAGS=-DDEBUG_KEYS bun upload` adds single-key serial commands (`bun monitor`). This
list is the one home for them; the handler is the `#ifdef DEBUG_KEYS` block in `src/main.cpp` `loop()`.
Any key except `Z`, `i` and `l` counts as idle activity. Keep on-device captures short (minutes):
compress the schedule with the flags below instead of waiting real hours.

The care keys `f` (meal), `x` (snack) and `d` (drink) obey the refusal (need-pacing D2): at Hunger or
Thirst 80 or more (a snack: Hunger 100) the pet says "I'm full!" / "I'm not thirsty!" and nothing changes, so get low first
(`F` +1 h, or wait). They ignore the button rests and never start one.
`N` then `D` (night, then day) is a real wake edge: it applies morning appetite (Hunger to 25, Thirst to 30,
`[care] morning appetite`); `K` does too when its 8 h gap spans the wake time (`[care] morning appetite (boot)`).
`K` catches up every hatched animal (off-screen ones at grandma's skipped; the active one skipped while an egg or
at grandma's) and prints a `[herd] caught up` line for each.
Every hatched animal (every-animal-alive): `[herd] <tag> <slot> <species>[ (active)] H T F C poop sick away
tucked missed grumpy<s>s at=<home|school|grandma> badge=<none|house|moon|food|drink|play|clean|medicine>`, one
line per hatched animal (the active one from `pet`). Printed at boot (`boot`, after the first night/school flags,
before the catch-up), after the catch-up (`caught up`, also on `K`), on an off-screen sick/away/tucked/missed
change (`change`), after `F` / `N` / `D` / `S` and a call-home from school, and on `I` (`state`).

| Area | Keys |
|---|---|
| Clock and care | `F` +1 h (every animal: `pet` and the herd, one step each) · `D` / `N` force day / night (every animal at the key press; a wake edge gives the off-screen ones morning appetite at once) · `S` force school (toggle; every animal, each with its own hatch-day exemption) · `I` every hatched animal's `[herd]` line, the active one included (from `pet`) · `M` school/night at 10:00 (toggle) · `V` cycle a school holiday (covers today / ended yesterday / none) · `K` 8 h catch-up (every hatched animal) · `b` tuck in (the active animal only) · `H` call home (as the button: from school every animal comes home, from grandma's only the active one, with the welcome banner: `[care] welcome home from grandma's: banner`) · `A` off to grandma's now (sick + away; `H` brings it back) · `m` medicine · `x` snack · `f` meal · `d` drink · `p` play · `k` kick · `c` bath (toggle) · `o` poop to the cap · `i` state + clock (known/unknown, local time, last sync, last check) |
| Look and effects | `e` cycle a forced emotion · `a` hide/show the pet (away) · `w` 10 s synthetic finger sweep · `Y` toggle baby / grown-up proportions (RAM only, keeps the body width; the first press from a stage gives baby, the second grown-up) · `Q` the tap hop · `q` heart burst · `y` picture bubble · `n` four banners at once · `z` next thought bubble now · `J` cycle a date override (needs a synced clock) · `L` NL/EN |
| Life | `g` +1 life day · `l` life counters / style / current flourish style (a teen's leader) / rate / nap, then the active animal's `[wardrobe] <species> ms=M pieces=0xMS ideas=N style=0xS counts=a/b/c/d worn=W owned=0xMASK (l)` line (`worn` 0 = auto, 1..16 a `life::Piece`, 255 = nothing; `owned` bit p = piece p; the same line for every animal at boot, `(boot)`) · `r` cycle a forced style flourish (grown-ups flourish about every 4 min, teens hint every 8; under `LIFE_DEMO` 30 s / 60 s) · `E` reset life (panda = egg, others unstarted, every wardrobe fresh) and restart (with the erase screen open, `E` completes its 3 s hold instead) · `W` egg warmth 99 · `u` egg +25 warmth · `;` synthetic egg presses through the egg's press handler, cycling fast (10 a second, over the 2-a-second count limit) → calm (1 a second) → off (`[life] DEBUG: egg auto-tap ...`) · `7` start a pending party without a touch, once no banner shows (a growing-up party, else a milestone party) · `8` OK on the name keypad, and with its question up, yes (`[life] DEBUG: OK on 'Mochi'`, `yes to 'Mochi'`) · `_` a finger on the egg's back arrow for 150 ms (whether it shows or not; `[life] egg back: <egg> (warmth N) -> <pet>` when it works) · `?` a finger on the pet's name for 3.4 s, which opens the renaming keypad (`[life] name held (pink)`, `[life] rename <species>: <name>`) · `}` the other styles' accessories (fresh-days-and-wardrobe D10), a grown-up only: sets the next other style's count (cycling sparkly → sporty → sleepyhead → foodie, skipping its own style and any accessory already earned) to one short of its need and opens a fresh care hour for that kind, saved for good (a press that moves on leaves the earlier style one short, so use a test animal; `[wardrobe] DEBUG: practice I -> N, one short: <care> brings the present`, then its `[wardrobe]` line; `practice needs a grown-up`, `every other style's accessory is earned`). The next counted care of that kind brings it: a bath counts only when the pet was dirty (`c` or the Bathroom's button, then `%`), a book by `R`, play by a game round (`v`, `j`), a snack by the Kitchen's button (`#` then its digit), a tuck-in only by a real tap on the bedtime lamp within the bedtime hour. The care keys `x`, `p` and `b` skip the style count, so they don't count here either. Logged without a key, for a grown-up's counted care: `[wardrobe] practice K -> tiara a sweatband b nightcap c chef d[, a present]` (K = the `life::CareKind`), with a present also `[wardrobe] ... (care present)`, then, once the pet is free and the screen lit (no wait limit: a tuck-in's shows in the morning), `[wardrobe] care present: banner, piece P` and `[today] care present: piece P on`; with today's idea at the same care, one present banner follows the happy one (`[today] idea present: piece P on`) |
| Play | `v` catch round (a synthetic finger sweeps it) · `j` memory game, auto-solved · `t` grant all seven tricks and perform the next · `R` a counted BOOK read (gap ignored) |
| Swap and picker | `s` next species · `-` previous species · `P` open the picker · `B` close it · `$` (picker open) the bottom row's boxes in screen pixels (`[picker] row back\|more\|gear\|battery: x a..b (N wide) y ...`, `[picker] battery outline\|tip\|fill: ...`), LVGL's hit search at the battery icon's centre (`[picker] hit search at X,Y: the picker's panel (it absorbs the tap)` is the pass) and a synthetic tap there, which must leave the picker open. Logged without a key: `[picker] battery N steps green\|orange\|red` (or `hidden`) when the icon is built and each time its look changes while the picker is open, and `[picker] gear dot: X.Y.Z is newer than <installed>` when the picker opens with a newer version known (update-notice; no line, no dot) |
| Power | `Z` next idle stage now (doze > dim > dark) · `!` `abort()` (inside the night window it must boot dark) |
| Battery | `=` cycle a fake cell voltage: off → 3900 → 3655 → 3620 → 3440 → off (`[battery] DEBUG fake <mV>\|off`). It replaces the ADC samples (spread 0) from the next read on, so the level moves as for a real cell, after three reads: 3900 Ok 64%, 3655 Low, 3620 VeryLow, 3440 Empty. Works with the picker open. Logged without a key: `[battery] <mV> mV (±<spread>) <pct>% <Level>` on every read (`--%` while Unknown): three at boot after Wi-Fi is off, one on every dark wake before anything lights, and one every `BATTERY_READ_MS` while lit. While Low or VeryLow the thought bubble shows the plug: `[bubble] plug`, in place of a daydream (any mood) or as every third bubble beside a wish (`z` shows the next one now) |
| Settings | `T` virtual BOOT down/up (a `T` ... `T` shorter than 3 s is a short BOOT press: "sleep now") · `Y` confirm the settings prompt · `C` cancel it · `O` the settings confirm (as a 3 s gear hold) · `G` restart into settings · `U` restart into first-time setup · `X` forget the settings and restart (a dev build re-seeds from `.env`; never leave a board with `complete=0`) |
| Room bars | `#` then `1`..`6`: a synthetic tap on the n-th button (left to right) of the page shown now (`[bar] debug tap N: id I, box ...`, then `[bar] press I (page P)`; a missing button logs `no such button shown`). A digit right after `#` is not its own key. Taps don't set the held-finger state, so a bath scrub needs `c` (and a hold needs `\`, below). Logged without a key: `[actionbar] page N` on each page switch, the build's per-page boxes, `[bar] I not now (sun\|moon\|heart)`, `[play] corner button I: asleep, nothing starts`, and in a `DEBUG_KEYS` build `[actionbar] id I look normal\|resting\|not-now` and `[actionbar] id I rest step S/24` |
| Rooms | `]` / `[` next / previous room (logs `[rooms] frame N` and `[rooms] switch total` for the change) · `>` / `<` a synthetic tap on the right / left arrow tab (the real touch path: `[rooms] tab -> N, badge "Keuken"`) · `\|` show the tap-through probe (a magenta square on the Grove tile, right of the pet), log LVGL's hit search there and tap it (`[rooms] probe: PRESSED ...`); again hides it. Logged without a key: `[rooms] nav on/off` when the tabs rest or return, `[rooms] auto -> N (why)` for each automatic move (`grandma's`, `school`, `egg`, `catch sky`, `game end`, `wake: day/night/...`), `[rooms] scenery paused\|running (room N, particles M)` when the Grove leaves or returns to the screen. `h` also prints `[rooms] scenery ...` (passes run so far, live particles, a cloud's x: frozen indoors) and one line per indoor tile (child 0 = the backdrop, the poop objects' indices, how many are shown) |
| Finger | `\` then steps of `x y ms` with `;` between them, then `.`: a scripted finger in screen pixels in place of the panel, read through the real touch path (at most 16 steps; `x` -1 = no contact), so it does what the synthetic taps can't: holds, slides, contact drops, a finger that stays down while a screen closes. E.g. `\30 13 2000.` holds the name for 2 s; `\60 210 100;60 100 200.` presses the picker's back button and slides off. Logs `[touch] script, N steps: ...`, `[touch] script done` |
| Shortcuts | `*` then `0`..`5`: a synthetic tap through LVGL's real pointer path on the thought bubble's centre (`0`: whatever shows, a wish, today's idea, a daydream, the morning dream or the plug; `[rooms] debug tap: no thought bubble shown` when none), a meter's touch area (`1` tummy, `2` drink, `3` fun, `4` clean) or the pet's name (`5`). A digit right after `*` is not its own key. To get a wish: `N` then `D` (morning appetite: Hunger 25, Thirst 30), which wishes for food, and after `f` for a drink; `A` then `H` (sick) wishes for medicine; then `z` shows it now. A daydream needs every need at 40 or more and a happy pet, then `z`. Logged: `[rooms] shortcut wish\|idea\|meter <what> -> N` (the room moved; an idea goes where it can happen, starting nothing; a cuddle idea's bubble is not tappable, `shortcut idea cuddle: stays` if it ever is), `... : already in N`, `... ignored: nav off`, `... ignored: a cuddle is going on`; `[bubble] cloud centre X,Y, right\|left of the head` when the cloud shows or flips sides; `[fx] bubble X,Y WxH tail left\|right (head X,Y half W)` for every speech bubble |
| Weather | `` ` `` the kept forecast an hour further (`[weather] DEBUG: hour N of M`), so a `WEATHER_FAKE` build walks through its letters. Needs the time and a forecast |
| Grove | `@` a synthetic tap through LVGL's real pointer path on the Grove's star bar, one target (`[grove] debug tap star bar, box ...`, then `[rooms] shortcut star <bedtime\|tummy\|drink\|fun\|clean> -> N` for the room the pet needs most, or `[rooms] shortcut star: nothing needed`; `the Grove's stars are not shown` off the Grove page) · `+` +1 good-care day for the active animal with its reveal pending (no day number changes; for the unlocks: flowers from 1, a pond at 3, a swing at 5, a treehouse at 8, logged `[grove] unlocks lvl=L flowers=F`). It changes the saved record for good, so use a test animal. The reveal then waits for a touch (once no banner shows and no growing-up party is pending): in a `DEBUG_KEYS` build the synthetic taps (`<` `>` `\|` `#` `@` `*`) count as the child's finger, e.g. `\|` (a tap on the Grove that presses nothing) or `>` (a tab: the room changes at the press, so the reveal plays in the Kitchen and its burst when the Grove shows again; `[grove] reveal ...`, `[grove] reveal burst ...`) · `&` +1 grove day for good (`[grove] DEBUG: +1 grove day -> day D`): the saved day clock's last day goes up by one, so the day never steps back and a restart keeps it; the active animal is scored for the new day at once (its stars start at 0, and an open day with 6 stars is credited, as at a real day change) and its day's surprise rolls over (`[today] <species> ... (roll-over from day D)`; an egg or an unnamed pet: `[today] <species>: no surprise (not hatched and named)`). The real day change then waits until the calendar (or the powered-on count) passes the new day, so use a test animal. `g` moves only the life day, not this one. · `{` today's scene: the next kind (butterfly, ladybug, snail, bird, hedgehog, frog, wet, wind, round again), saved with the visitor not met (`[today] DEBUG: scene -> <kind> (not met)`, `(not one of this world's visitors)` when the biome's mask leaves it out, then the `[today] ... (debug scene)` line); after `todayLook`, so an egg or an unnamed pet has none (`no scene to set`). A visitor shows in the Grove all day, however often it is tapped, while the pet is home and awake outside the night window (`D` forces day; `N` forces night, and it says goodbye); wet and wind show their weather in the Grove outside the night window (`[today] weather rain\|snow\|wind`, then `none` when it ends; `[grove] puddle a puddle\|a snow pile\|none at X,Y WxH`, `[grove] grass sway x2 (wind)\|normal`): wet is a snow day only with a known date in the snow season, so with the board's December date `J` to a date outside it (10 Apr) shows rain · `/` the visitor's goodbye now, as at the night window (visitors-stay-and-play D5): it does its move, leaves by the nearest edge and is not shown again that day (`[today] visitor <kind> says goodbye (debug)`, then `[today] visitor <kind>: gone` once it is off screen); `{` clears that (so do a new day, an animal swap and a restart), and `[today] DEBUG: no visitor to say goodbye (none due today (or it already said goodbye) \| it is not on screen in the Grove, or already leaving)` when there is none. Logged without a key, with the visitor on screen in the Grove when the night window starts (`N`) or the day rolls over (`&`): `[today] visitor <kind> says goodbye (night\|new day)`; with it elsewhere (another room, a nap, away) it just hides · `5` the next BOOT wake from dark counts as a waking tap (build without `POWER_NO_SLEEP`; `Z` three times, then `--boot`: `[power] wake touch`, then `[grove] reveal ... (waking tap)`) · `^` hide / show the grove's unlocks (a same-animal frame-time A/B with `0`) · `%` a synthetic scrub over the pet for 4 s, which completes a running bath (`c` or the Bathroom's button first) through the real `bath::tick` · `i` also prints the active animal's `[grove]` line and the powered-on counter. The stars are earned by `f` (a taken meal), `d` (a taken drink), `p` (quick play), `b` (a tuck-in, at night) and a completed bath, as by the buttons, when the care counts (the meter was below 60, or the night's first tuck-in) and its kind earned none in the last hour. Logged without a key: `[grove] <species> day=D stars=N good=G lvl=L reveal=R (starsDay, credited) (why)` for every animal at boot and for the active one on each score (`boot`, `wake`, `swap`, `day`, `credited`) or new star; `[grove] star <meal\|drink\|play\|bath\|tuck-in>: earned, pop[ + slot sparkle]`; for a care that earns none, the reason: `[grove] meal: green (63), no star`, `[grove] play: paced, no star`, `[grove] tuck-in: not the first tonight, no star`, `[grove] tuck-in: early morning (HH:MM), no star`, `[grove] <kind>: 15 stars already today, no star`; `[grove] record v1: powered-on N min, clock anchor ...` at boot; the day's surprise (fresh-days-and-wardrobe: today's idea, the visitor, the weather): `[today] load v1` or `[today] fresh (...)` and `[today] <species> day=D scene=S idea=I flags=0xF (met M done D told T) recent=a/b/c prev=0xHH@P (boot)` for every animal at boot, then for the active hatched, named animal at its day's first lit look (`first look`, or `roll-over from day D` on a new grove day); the scene is a visitor (`butterfly` .. `frog`, none pickable until their icons exist), `wet` or `wind`, the idea one whose icon exists (all eight have one; a visit only once its unlock shows). Today's idea: `(` sets the active animal's idea to the next one it may have (a visit only once that unlock shows) and clears its done flag, saved (`[today] DEBUG: idea -> <idea> (not done)`; run it again to cycle; `no idea to set` for an egg or an unnamed pet) · `)` sets the active animal's ideas come true to 6 (again: 14, so it has the sun hat and the beanie), saved (`[today] DEBUG: ideasDone -> 6`, then its `[wardrobe]` line), so the next idea that comes true brings the sun hat. Then `z` shows the idea bubble now (every need at 40 or more and a happy pet), `*0` taps it. Logged without a key: `[bubble] idea <idea>` when it shows, `[bubble] hide (idea done)`, `[today] <species> idea <idea> came true: ideas N[, a present]` with the `[today] ... (idea done)` and `[wardrobe] ... (idea)` lines at the care that made it happen, then, once the pet is free, `[today] idea reaction: hearts, dance on\|refused, banner[s happy + present]` and `[today] idea present: piece P on` as the happy banner leaves (`[today] idea reaction dropped (...)` after a swap or a minute of a busy pet; after the minute, a present it brought still comes as a care present: `... (the pet stayed busy), its present waits`, then the `care present: banner` lines). The morning dream (no key of its own): after `&` (a new grove day, so yesterday's highlight moves into `prev=0xHH@P`: idea in the low nibble, visitor in the high one), the next touch with the pet awake and home (a synthetic tap such as `\|` counts) logs `[today] first touch of day D: the dream may come`; once no party, milestone, reveal, greeting or banner is ahead of it: `[bubble] morning dream <idea\|visitor\|daydream> (the idea done\|the visitor met\|a daydream; prev 0xHH@P, day D)`, 5 s later `[bubble] morning dream <name> told` and `[today] ... (... told 1) ... (dream told)`; `[bubble] hide (paused)` when the pet gets busy first (it comes back at the next turn); `[bubble] morning dream: no picture, none told` for an animal without daydreams. None on the hatch day (life day 1, `g` moves it) |
| Grove play | `~` then a digit: a synthetic tap through LVGL's real pointer path on the resting ball (`0`), the first flower (`1`), the pond (`2`), the swing (`3`) or the treehouse's hut (`4`) (`[grove] debug tap <what> at X,Y`, then `[grove] press <what> ...`; `not shown` when it isn't), or on the pet's middle in any room (`5`: a trick or a hop), or on the day's visitor (`6`: `[grove] debug tap visitor at X,Y`, then `[grove] press visitor ...`; with the pet free, the moment together: `[grove] visit <kind> start: reach +N (pet box x a-b), Fun a -> b`, `... arrived: head at X,Y (start X,Y)`, `... done \| cut short (<why>)` (also `night` or `the visitor left`) and `[rig] visit <kind>: frames ..., renders ...`; the visitor's half logs `[today] visitor <kind> moment: from X,Y to its spot X,Y (twin on; pet x a-b, head X,Y half W[, guessed], body X,Y-X,Y[, guessed])` at the tap, `[today] visitor <kind>: back on its wander at X,Y (twin off)[, now its goodbye]` when its rejoin ends (about 2.85 s after the tap) and `[today] visitor <kind> moment over (<why>): rejoins its wander \| already on its way back \| the twin went with the Grove` at the visit's end (`<why>` is `done` or `cut short (<why>)`; `rejoins its wander` when it cut the moment short, from where the visitor is, `already on its way back` once the back hops had started, the usual `done`; `the twin went with the Grove` after a room change), `[today] visitor <kind>: left the Grove mid-moment, twin off` when the room changes during the moment or its rejoin, and `[today] visitor <kind>: no moment for it (the pet plays alone)` when the visitor can't start it (not shown, or saying goodbye); a `~6` during the moment logs `[grove] tap <kind>: playing with it already` only when a Grove press target (a flower pad, the ball) lies under the visitor, as the twin takes no press itself (otherwise the press reaches nothing, or the pet's hit area in front); otherwise `[today] visitor <kind>: its move at X,Y`, `[grove] tap <kind>: <why>, the <kind> only does its move` and `[today] <species> meets the <kind> at X,Y: its move, hearts`; the visitor stays and wanders on either way; the day's first tap also logs `[today] visitor <kind> met (first today)` and the `[today] ... (visitor met)` line, later taps write nothing; `not shown` when there is none: not a visitor day, it said goodbye, the night window, asleep, away, another room), or on the wet day's puddle or snow pile (`7`: `[grove] debug tap puddle at X,Y`, `[grove] press puddle ...`, then `[grove] visit puddle\|snow pile start: reach +N (pet box x a-b), Fun a -> b` and `... arrived` / `... done`, or `[grove] tap puddle\|snow pile: <why>, the puddle only ripples \| the snow pile only puffs`; `not shown` when there is none: not a wet day, the night window, another room) · `~8` clears the active animal's star pacing (RAM; `[grove] DEBUG pacing cleared`), so the next care of each kind can earn a star again without waiting a real hour (`F` moves world time, not the hour) · `~9` toggles the no-star mode (RAM only): `careStar` earns nothing (`[grove] <kind>: DEBUG no-star mode, no star`), so the kick or quick play can be checked on an animal whose sixth star would credit a day. A digit right after `~` is not its own key. Logged without a key: `[grove] ball resting in the grass \| hidden` (hidden while the kick runs, for an egg, away, in a game), `[grove] ball shown \| none for this animal at X,Y` (boot, swap), `[play] grove ball: kick (Fun a -> b, weight w)` or `: <why>, no kick`, `[grove] visit <u> start: reach +N (pet box x a-b), Fun a -> b`, `... arrived: head at X,Y (start X,Y)`, `... done \| cut short (<why>)`, `... back on its spot` (the pass after a cut), `[grove] tap <u>: <why>, the <u> only reacts`, `[grove] tap flower N: wiggle`, `[play] show-off in the Grove (N s after the last touch)` after the `[play] trick <name>` line, and `[rig] visit <u>: frames ..., renders ...` (frame time during the visit). The `i` key also prints `[play] <sp> pts=P books=B tricks=0xMM` |
| Profiling | `0` frame profiler on/off · `9` object-tree dump · `6` invalidation probe · `1` decor off · `2` / `3` / `4` toggle scenery / HUD / action bar · `h` heap line |

Setup mode has its own keys (`src/setup/setup_mode.cpp`): `E` / `N` language, `n` next, `r` rescan,
`z` form dry run, `V` a Save of a made-up child, `h` heap, `p` a picture of the screen (below), `P` one of every new screen, `8` a 32-character network name, `l` then `y` / `C` Later and its confirm,
`1`..`6` go to a phase (step one, join the stored network, step two, help, failed, offline; step two and help need the home
network, so from elsewhere they join first: press again), `7` the "Vul de rest in" screen, `x` step one sent with a wrong password
(RAM only), `w` "another Wi-Fi", `f` fix Wi-Fi, `o` continue without internet,
`i` shortens settings mode's 10 min return to the pet **and** first-time setup's deep-sleep limit to 60 s each
(`[setup] DEBUG_KEYS i: settings timeout 60 s, setup sleep 60 s`; the dim stays at 2 min, so the sleep comes first),
`S` deep sleep now, on any setup screen, the language one too (logs `[setup] deep sleep (debug): touch armed|on release`;
hold a finger on the screen first for the "on release" pressure case). A tap or BOOT wakes it as a fresh boot.

**Pictures of the screen** (DEBUG_KEYS): `p` in setup mode, `"` in the pet, redraws the whole screen and sends it over
serial too (`[px]` lines, 1-6 s). `.venv/bin/python tools/screen_png.py LOG OUT_PREFIX` makes the PNGs. They show what is on the
screen, the home network's name included: don't commit those.

Serial lines worth watching: `[rig]` (frame time every 3 s, the pet's own draw ms, `[rig] head anchor`,
`[rig] idle <pose>`), `[power]`, `[care]` (the boot line lists each school day's own window, then bedtime and wake time in minutes:
`[care] school days=0x3E Mon 08:30-15:30 Tue 08:30-15:30 ... Fri 08:30-15:30  night 1200-420 (min)`), `[daynight]`, `[save]`, `[swap]`, `[life]`, `[play]`, `[heap]`.

Build flags (add to `PLATFORMIO_BUILD_FLAGS`, e.g. `"-DDEBUG_KEYS -DPOWER_NO_SLEEP"`):

| Flag | Effect |
|---|---|
| `-DPOWER_NO_SLEEP` | the power chain stops at Dimmed (never dark), and a short BOOT press in the pet does not go dark (`[boot] short press: sleep skipped (POWER_NO_SLEEP)`). Serial input cannot wake light sleep, so use it with `DEBUG_KEYS` for long serial sessions. (Not `NO_SLEEP`: ESP-IDF's `rtc.h` has an enum of that name.) |
| `-DSETUP_PAGE_OPEN_MS=N` | on the home network, how long after its last request the setup page still counts as open (default 300000) |
| `-DSETUP_SLEEP_MS=N` | first-time setup deep-sleeps after N ms with no touch, BOOT press or joined phone (default 300000, 5 min). Works without `DEBUG_KEYS`; with it, serial `i` in setup mode sets 60 s at run time |
| `-DPOWER_TEST_TIMER_MS=N` | a silent timer wake at least every N ms while dark (unattended checks of the dark path) |
| `-DSCHEDULE_FROM_BUILD` | the `-DCARE_*` times (bedtime, wake, school days/start/end, the same start/end on every school day) win over the stored settings, to shift the schedule a few minutes ahead without the portal (`[power] edge ...`, `[power] timer Ns (edge)`) |
| `-DTIME_CHECK_MIN=M` | moves the nightly time check (with `SCHEDULE_FROM_BUILD`, inside the shifted night) |
| `-DPOWER_TEST_NTP_FAIL` | skips the Wi-Fi join on the quiet boots (nightly check, clock retry): the router-off stand-in |
| `-DPOWER_TEST_CLOCK_RETRY_MS=N` | the first clock retry N ms after boot (then doubling, cap 8 h) |
| `-DUPDATE_CHECK_ANY_BOOT` | the version request runs at every boot that synced the time, not only at the nightly check: its `[update]` lines (heap, stack left, duration) in a minute instead of a night |
| `-DWEATHER_FETCH_ANY_BOOT` | the same for the weather request (`[weather]` lines) |
| `-DHOLIDAYS_FETCH_ANY_BOOT` | the same for the holiday request, once a school region is chosen (`[holidays]` lines) |
| `-DWEATHER_TEST_PLACE=511,37` | this position (tenths of a degree) is the home town while none is stored |
| `-DWEATHER_URL=\"https://host:port/path\"` | the weather request goes there, for a local test server |
| `-DHOLIDAYS_URL=\"https://host:port/path\"` | the same for the holiday request |
| `-DWEATHER_FAKE=\"CFORSW\"` | a made-up forecast, one letter per hour from now, repeated: clear, few clouds, overcast, rain, snow, windy; `-DWEATHER_FAKE_TEMP=N` its temperature |
| `-DUPDATE_URL=\"https://host:port/path\"` | the version request goes there (a name or an IP address, HTTPS only; any certificate is accepted), for a local test server. `UPDATE_PAGE` is the address shown to the grown-up |
| `-DUPDATE_FAKE_LATEST=\"9.9.9\"` | that version counts as the newest known one, without network: the dot on the picker's gear and the line on the settings page |
| `-DDEBUG_OFFLINE` | skips Wi-Fi (the offline nap comes after 20 s) |
| `-DLIFE_DEMO` | a life day lasts 3 minutes (see below) |
| `-DBATTERY_FAKE_MV=N` | a fake cell voltage from boot (cell mV, e.g. 3655), as the `=` key sets it; works without `DEBUG_KEYS` |
| `-DBATTERY_READ_MS=N` | the battery read interval while lit (default 30000), e.g. 5000 so three reads take 15 s in a capture |
| `-DBATTERY_BLINK=1` | build the red low-battery blink in (default 0, off: the cell covers the LED in the case). The two flags below only matter with it on |
| `-DBATTERY_BLINK_MS=N` | the red blink's period while VeryLow or Empty (default 60000), e.g. 20000 for a short capture (`[battery] blink`, dark `[power] timer Ns (blink)`) |
| `-DBATTERY_BLINK_ON_MS=N` | how long each red blink stays on (default 2000) |
| `-DBATTERY_CHECK_MS=N` | while the battery is empty, the dark timer's battery read every N ms (default 300000), e.g. 30000 for a short capture (`[power] timer Ns (battery check)`) |
| `-DBATTERY_SCALE=F` | pin mV → cell mV (default `2.000f`, the 100k/100k divider); the per-board value after the calibration below |

`bun run serial:capture --boot "t:0.3"` presses BOOT through DTR, which wakes a dark board.

### Battery calibration

Once per board, with a cell fitted. USB may stay plugged in (the log needs it): the meter and IO34 see the same node, so read both at the same moment.

1. Run `bun monitor` and let the pet sit lit for a minute, so a few `[battery] <mV> mV (±<spread>) ...` lines come in.
2. Measure the cell with a multimeter, on the battery connector's + and −, at the same time.
3. New scale = the current `BATTERY_SCALE` × meter mV / logged mV. Set `BATTERY_SCALE` in `include/care_config.h` (or pass `-DBATTERY_SCALE=2.035f` for a try), upload, and check that the log is within 50 mV of the meter.

## Life stages: testing growth

- Serial `g` (needs `-DDEBUG_KEYS`) adds one life day to the active animal; the stage rises and a party is pending until the pet is home, awake and touched.
- `-DLIFE_DEMO` (`PLATFORMIO_BUILD_FLAGS="-DDEBUG_KEYS -DLIFE_DEMO" bun upload`) makes a day last 3 minutes by ignoring the calendar and counting each real minute as 480 awake minutes: baby, kid, teen, grown-up in about 20 minutes, with `[life] stage` lines.
- Simulator: `bun run sim -- --shot x.png --stage 1..4 [--gift 1|2|4|8|16|32 | --piece NAME] [--width F]` shows each stage's size and a worn accessory (a gift bit, or any wardrobe piece by name) and a body width.
