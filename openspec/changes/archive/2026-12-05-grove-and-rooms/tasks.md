# Tasks

Every prerequisite change is archived on `main`. Each numbered group is one story: build it, `bun upload`, verify it on the device, and commit it. Light checks only. Stories 1–7 stand on their own; story 8 (grove play) and story 9 (swipe) come last.

## 1. Rooms skeleton and slide measurement

- [x] 1.1 Set `LV_USE_TILEVIEW 1` in `include/lv_conf.h`. In `ui::buildScene` (`src/ui.cpp`), create a horizontal 5-tile `lv_tileview` with drag scrolling off, and make the existing scene tree, including the decor layer, the Grove tile's children. Add a non-clickable overlay container above it, with no opacity or transform style, and move these there from `src/main.cpp` (design D1):
  - the pet and the foreground pool;
  - the kick ball and the kite;
  - the pet hit object, the sponge, the blanket and the lamp.

  Verify on device: the grove scene, pet, eating, bath, bedtime and kick look exactly as before. A test tap on a clickable object placed on the Grove tile (outside the pet) is received through the overlay.
- [x] 1.2 Add `src/ui/rooms.{h,cpp}` with:
  - plain-coloured placeholder backdrops;
  - the arrow tabs (32 × 56 px at y 86–142, the neighbour's picture, the inward one only at the ends);
  - the dots at y 30;
  - `rooms::go(i, anim)`;
  - the room name shown about 1.2 s in the top-bar badge through `tr()`, with NL/EN `ui-text` entries (Slaapkamer, Badkamer, Tuin, Keuken, Spelhoek).

  Verify on device: tapping the tabs reaches all five rooms in order (Bedroom, Bathroom, Grove, Kitchen, Games corner) with their Dutch names shown, the ends don't wrap, and the pet stays put while rooms change.
- [x] 1.3 Measure. Log each frame's time during a Grove→Kitchen slide and the total slide time, plus `logHeap` after the build. Keep the animation only if every frame is under about 45 ms and the slide is under 400 ms; otherwise `rooms::go` uses `LV_ANIM_OFF`. Record the numbers in the commit message. Verify: the serial log shows the frame times, and the chosen mode matches the rule.

## 2. When rooms rest, and where the view goes

- [x] 2.1 Add `navAllowed()` (design D2). It is false in the Bath, Bedtime-open, Catch and Memory modes, for an egg, and while away or at school. While it is false, hide the tabs. A tucked-in, sleeping pet keeps navigation. Verify on device:
  - in a bath, the tabs are gone and taps where they were do nothing;
  - after the lamp tap, the tabs are back, and the Kitchen is reachable for a night meal, which the pet eats before sleeping again.
- [x] 2.2 Add the automatic moves (design D8), all instant:
  - egg, away or school starting → Grove;
  - the screen lighting from dark (tap, BOOT or schedule) → Grove for an egg, away or school; otherwise Bedroom in the night window and Grove outside it;
  - a game ending → its start room.

  Verify on device:
  - with the care-rules `DEBUG_KEYS`, sending the pet to grandma's from the Kitchen shows the Grove;
  - a dark device in the Kitchen woken by tap at 16:00 shows the Grove;
  - the bedtime schedule wake (fast-forwarded with the debug keys) shows the Bedroom;
  - a tap on the dark screen at night while the pet is at grandma's shows the Grove with call-home.

## 3. Indoor rooms, per-room poop, outdoor-only scenery

- [x] 3.1 Draw the four indoor backdrops in `src/ui/rooms.cpp` (design D4), culled against the clip area:
  - the wall and floor in theme day/night colours;
  - the window with `SKY_COLOR` and the sun or moon;
  - the furniture.

  `setSkyPhase` invalidates them. Verify on device with `DAYNIGHT_DEMO 1`: every room's window and chrome follow the phase, and no furniture covers the pet or the tabs.
- [x] 3.2 Give each tile its own four poop objects, with the Grove keeping the existing `s_poop` in its layer, and have `ui::setPoops` show the count in every tile (design D5). Verify on device with `DEBUG_KEYS` `o`: the poop appears in every room at the same spots, and grass is still in front of the poop in the grove.
- [x] 3.3 Run `ui::animateScenery()` and the season's ambient drift only while the Grove tile is on screen (design D6). Verify on device:
  - indoors, the serial log shows that the scenery isn't animating;
  - with a winter debug date, no snow shows in the Kitchen;
  - returning to the Grove shows clouds, grass and snow moving.

## 4. Room bars and care in its room

- [x] 4.1 Add pages to `src/ui/actionbar.*` (design D3): `ActionDef.page`, per-page even layout and hit areas, and `setPage`. Ids stay global, so `setRest`, `nudge`, `setLatched` and `setIcon` keep working. Build the pages in `src/main.cpp`:
  - Kitchen: meal, drink, snack;
  - Bathroom: bath, medicine;
  - Bedroom: bedtime, BOOK;
  - Games corner: catch, memory, quick play;
  - Grove: a star-widget placeholder and animals;
  - Grove-away: call-home and animals.

  Draw three new 20 px icons (catch, memory cards, sun) with `bun run icons:draw` and compile them with `bun run icons`. The animals button shows the active animal's face (`rig/face_icon`).

  Remove the context button and the PLAY → menu path from the room UI. Verify on device: each room shows exactly its buttons, every touch area is at least 56 × 44 px, and need-pacing's rest rings still fill on FEED and DRINK.
- [x] 4.2 Add the "not now" look, `actionbar::setAvailable(id, bool)`: pale colours by recolouring with no opacity, no ring, a wiggle on press, and the pet's sun or heart bubble. Drive it for bedtime outside the night window and medicine while well. Verify on device: by day the Bedroom's bedtime button is pale and wiggles with a sun bubble, while a resting DRINK in the Kitchen is grey with its ring.
- [x] 4.3 Wire care into its room:
  - the bath and its sponge run in the Bathroom;
  - bedtime's lamp and blanket run in the Bedroom, with the bed drawn behind the pet;
  - meals, drinks and snacks are given in the Kitchen;
  - catch switches instantly to the Grove's sky and back (design D4b);
  - quick play's rotation drops the kick.

  Verify on device: a full bath, a bedtime, a snack and a catch round each happen in their room, and the catch round shows the biome sky and then returns to the corner.
- [x] 4.4 Update `README.md`'s controls description and `docs/architecture.md` §10 (action bar) for rooms and per-room pages. Verify: `grep -rn "Five actions\|5 action buttons\|context button" README.md docs/` finds only the updated text.

## 5. Shortcuts to the room that helps

- [x] 5.1 Make the wish bubble a clickable object on the overlay, above the pet hit object. A tap moves to the granting room: food or drink → Kitchen, ball → Games corner, soap or medicine → Bathroom. Daydreams are not tappable. Keep the bubble clear of the tab band. Verify on device: tapping a drink wish in the Bedroom shows the Kitchen and nothing is drunk; a daydream tap does nothing.
- [x] 5.2 Make the four `hud` meter slots clickable, with hit areas of their slot width × y 0–33, leading to their room. The name, age and badge stay non-clickable. All shortcuts do nothing while `navAllowed()` is false. Verify on device:
  - each meter lands in its room and nothing is eaten;
  - a tap on the name does nothing;
  - a meter tap during a bath does nothing.

## 6. Grove rules, stars and saving

- [x] 6.1 Add the hardware-free `src/core/grove.{h,cpp}` with `groveDay`, `earn`, `score`, `level` and `flowers` (design D12: a wake-to-wake day, and `earn` scores before it resets and reports a new star). Add it to `[env:native]` in `platformio.ini`. Add about 7 small Unity tests in `test/`:
  - three stars credit once across repeated `score` calls;
  - two stars credit nothing;
  - a tuck-in at 00:20 and a meal at 06:50 belong to the previous evening's day;
  - a star earned on a new day first credits a good old day;
  - `earn` reports a star as new only once per day;
  - levels arrive at 1, 3, 5 and 8;
  - good-care days never decrease.

  Verify: `bun native` passes.
- [x] 6.2 Add `src/io/grove_save.{h,cpp}`: the versioned `grove` key with the global `poweredOnMin` no-clock counter. It is saved at most every 15 min and in power-saving's save-before-sleep step, with defaults when absent (design D12, D13). Compute the grove day from the local time and the wake time, or from `poweredOnMin` when the clock is unknown. Call `score` at the wake transition, at boot and on species activation. Verify: the serial log prints `[grove] <species> day=… stars=… good=…` at boot, and the values survive a reboot and a dark sleep.
- [x] 6.3 Hook the stars at the existing care points in `src/main.cpp`:
  - meal → tummy;
  - a counted game, quick play or cuddle session → fun;
  - bath complete → clean;
  - `tuckIn` → bedtime.

  On a new star, pop a star particle from the pet in the current room. Verify on device: a meal in the Kitchen pops a star there; a second meal doesn't.
- [x] 6.4 Draw the Grove page's star widget (design D10): four 56 × 44 px targets, each a star with its 14 px picture, gold when earned and pale with an outline otherwise, and the flower mark on the third. A tap on a star moves to its room. The slot sparkles if a star is earned while the Grove is shown. Verify on device:
  - a meal and a bath turn the bowl and soap stars gold;
  - tapping the moon star shows the Bedroom;
  - a swap to another animal shows that animal's own stars.

## 7. Unlocks in every biome and the reveal

- [x] 7.1 Add the optional `const GroveLayout* grove` to `Biome` in `src/species/species.h`, null by default, and leave the existing initializers unedited. Add `src/ui/grove.{h,cpp}` with the default treehouse (own trunk), swing, pond (`SKY_COLOR` fill) and flowers draw functions. Insert them after the trees and after the grass respectively (design D9). Add a `DEBUG_KEYS` `G` key (+1 good-care day) for verification. (Done as `+`, added in story 6: `G` is "restart into Settings".) Verify on device: pressing `G` eight times on the panda, the duck and the flamingo shows:
  - flowers, then a pond at 3, a swing at 5 and a treehouse at 8;
  - nothing covering the pet, a poop or a tab;
  - grass swaying in front of the swing;
  - the pond darkening at night.
- [x] 7.2 Add the morning reveal, with the NL/EN `ui-text` entries for "Je tuin groeit!" and the unlock names (design D4c, D13). When `pendingReveal` is set, wait for the first touch after the screen lights, with the pet awake, home and in Normal mode. Then show the banner, play the burst at the newest unlock when the Grove is shown, and clear and save the flag. Verify on device with the care-rules `DEBUG_KEYS` fast-forward through a night after earning 3 stars:
  - an untouched schedule wake shows nothing;
  - the first tap shows the banner once;
  - it doesn't repeat after a reboot.
- [x] 7.3 Tune the default positions per horizon on all six animals, including the ball spot. Add a `GroveLayout` only for a biome whose props clash. Verify on device: a full grove in each of the six biomes looks clear of the pet, the poop, the tabs and the bar.

## 8. Grove play

- [x] 8.1 The ball in the grass (design D11): a scaled `lv_image` of the kick-ball prop at the layout's ball spot, only for `CAP_KICK` animals. A tap runs `PLAY_KICK` as a play and earns the fun star; the resting ball hides during the kick. Verify on device:
  - the cheetah kicks from the grass and its Fun rises;
  - the duck shows no ball;
  - quick play never kicks.
- [x] 8.2 Unlock visits (design D11). For an awake, well, home, idle pet, a tap on the pond, swing or treehouse starts a ~3 s visit:
  - whole-pixel hops toward the anchor, clamped on screen;
  - a pose series: sway, splash particles, or wave;
  - hops back.

  It runs through `pet_view` with priority kick > visit > tic > emotion, and counts as a quick play. Otherwise the unlock only reacts (sway or ripple), and flowers wiggle. Verify on device:
  - each visit plays and returns the pet to its spot;
  - Fun rises and the fun star is earned;
  - a tap while the pet sleeps only ripples the pond.
- [x] 8.3 Show-off tricks (design D11): in the Grove, a happy, awake, idle, home pet that knows a trick performs one at random about every 45–90 s. This never happens indoors, while a bubble shows, or once the doze has begun, and it changes nothing. Verify on device: a panda that knows wink shows off within 2 minutes idle in the Grove and never in the Kitchen; tapping the pet still performs a trick in every room.

## 9. Optional swipe

- [x] 9.1 (Closed at archive without building it: the swipe stays disabled, and the tabs and shortcuts are the only way to change room.) Only after stories 1–5 have been used on the device. Add the full-screen world-input object at the bottom of the overlay (design D2). On release, a drag with `|dx| ≥ 60` and `|dx| > 2|dy|` moves one room if `navAllowed()`, with the 160 ms re-press bridge. Verify on device:
  - a swipe across the sky changes room;
  - a 20 px wobble doesn't;
  - a long rub that starts on the pet, or a drag starting on a grove unlock, never changes room.

  If swipes misfire on the resistive panel, drop this story and say so in the change.

## 10. Docs and integration

- [x] 10.1 Update `docs/architecture.md` for:
  - the rooms tileview with the pet on a non-clickable overlay;
  - the action-bar pages and the "not now" look;
  - the shortcuts and the automatic moves;
  - the grove rules in core, crediting once per day, with levels that never decrease;
  - the `grove` NVS key and the optional `GroveLayout`;
  - visits as a `pet_view` writer.

  Keep `CLAUDE.md` a map: add a row only if a new doc owns something, and no counts. Verify: `docs/architecture.md` mentions each item, and `bun native` passes.
- [x] 10.2 30-minute soak:
  - move through all rooms 50 times and do one care action in each;
  - run a game, swap animals, and do a full grove via `G`;
  - let the device go dark and wake twice.

  Verify on device: no reboot or freeze, the `[heap]` minute logs stay flat, and the grove, stars and rooms are right after a power cycle.

## Workflow follow-up

- Just before archiving, re-copy every MODIFIED block from `openspec/specs/`, in case another change edited it since, and re-apply this change's edits:
  - `touch-controls`: "Action buttons" and "Accurate touch mapping";
  - `care-rules`: "Every care action is reachable" and "Care while away or at school";
  - `mini-games`: "Play menu" and "When games are available";
  - `power-saving`: "The screen dims and slows after the doze", "A tap wakes a dark screen" and "The schedule wakes the screen";
  - `ui-theme`: "List-driven action bar";
  - `pet-rig`: "Gaze during play and daydreams" and "Kick on the rig";
  - `visual-feedback`: "Bubble stays on-screen".
- If story 9 is dropped, remove the "Optional swipe" requirement from `world-rooms`.
- Run `openspec validate grove-and-rooms --strict`, then archive after the user has verified on the device.

## Open device checks (implemented and committed; for the maintainer to look at)

Stories are committed once they compile, `bun native` passes and the agent's serial checks pass. Their visual "Verify on device" items are collected here until the maintainer has looked.

- **Story 1:**
  - The grove scene, pet, eating, bath, bedtime and kick look exactly as before.
  - The tab and dot look.
  - Tab taps reach all five rooms with their Dutch names, and the pet stays put.

  Serial-verified: tap fall-through to a Grove-tile object, tab taps through all rooms, no wrap.

  Notes:
  - Rooms switch instantly. The measured slide was 140–158 ms per full-screen frame and 470–540 ms in total, against the 45 ms and 400 ms limits.
  - The grove layers draw at absolute x, so a slide would need tile offsets added.
  - Check whether the picker leaves the heap fragmented: the largest block went from 38.9 KB to 21.5 KB after opening it, with no baseline from the old firmware.
  - A mode entered from a debug key ends at once, because loop()'s `now` is older than the mode's stamp. This is a debug-key quirk, not a regression.

- **Story 2:**
  - In a bath, the tabs and dots are gone and the bath bar is clear. Tapping where a tab was does nothing. After the bath, the tabs and dots come back.
  - The bedtime blanket and lamp hide the tabs too: open them with the button.
  - Tucked in at night, the real tabs reach the Kitchen, and a FEED from the action bar is eaten. The pet then sleeps again about 5 minutes later.
  - A real tap on the dark screen lights the right room. The waking tap does nothing else.
  - An egg shows no tabs: a swap to an unstarted animal, then hatch.

  Serial-verified (DEBUG_KEYS, panda):
  - Bath: `nav off (mode 1)` is logged, a synthetic right-tab tap logs no `tab ->`, and the bath runs until `c`. After it, `nav on` is logged and the next tab tap moves to the Kitchen.
  - Tucked in under forced night (`N`, `b`): nav stays on. Tab taps went Grove → Bedroom → Kitchen, and the `f` meal took Hunger from 36 to 100.
  - Grandma's (the new `A` key) in the Kitchen logs `auto -> 2 (grandma's)` and `nav off (presence 2)`. A tab tap does nothing. `H` turns nav back on.
  - A reset while at grandma's logs `nav off (presence 2)` before the first frame, and a tab tap does nothing.
  - School (`S`) in the Kitchen logs `auto -> 2 (school)` and `nav off`. `S` again logs `nav on`.
  - A catch round started in the Kitchen logs `game from room 3` and, at the end, `auto -> 3 (game end), already there`.
  - Dark wakes by BOOT, built without POWER_NO_SLEEP, each logged before `backlight 255`:
    - Kitchen by day → `auto -> 2 (wake: day)`;
    - Kitchen under forced night → `auto -> 0 (wake: night)`;
    - at grandma's at night → `auto -> 2 (wake: grandma's), already there`.
  - Schedule wakes (SCHEDULE_FROM_BUILD, night 16:00–16:04):
    - dark in the Kitchen, the bedtime edge → `auto -> 0 (wake: night)`;
    - dark in the Bedroom, the wake edge → `auto -> 2 (wake: day)`.

  Notes:
  - `navAllowed()` is false in every mode but Normal (the legacy play Menu too), for an egg, and at school or grandma's.
  - The view is pinned to the Grove by level, not by edge, so the pin also covers a swap to an egg and a game that ends because the pet left. A pinned game end goes to the Grove.
  - A lit boot always opens in the Grove, even at night. The spec only covers a screen lighting from dark.
  - Games don't hop to the Grove at their start yet (D4b, story 4). So the game-end move is a no-op today, but it is logged.
  - If a bedtime edge finds the screen dozing or dimmed (not dark), the screen brightens in whatever room is shown. The move runs only when the screen leaves dark, as the spec words it.
  - Not verified by serial:
    - a real touch wake (BOOT took its place; both go through the same leave-dark branch);
    - an egg;
    - the Bedtime-open and Memory modes;
    - a game ended by a pin;
    - the 5-minute re-sleep after the night meal.
  - The debug-key quirk is fixed: the mode and bath idle checks are wrap-safe for a stamp newer than `now`.

- **Story 3:**
  - Each indoor room's look, by day and at night (`DAYNIGHT_DEMO 1`):
    - Bedroom: lavender striped wall, wood floor, window left, a shelf with books and a plant right, the bed with its headboard behind the pet and a rug.
    - Bathroom: blue wall with a tiled band, a mirror cabinet left, the window right, a pink tub (with faucet and foam) behind the pet, a bath mat.
    - Kitchen: peach wall, checker floor, the window and a table with a fruit bowl left, a fridge right.
    - Games corner: pink wall with dots, mint tiled floor, a toy box left, the window, a ball and two blocks right, a round rug.
    - The window glass is the live sky colour with the sun, or a crescent moon and stars at dusk and night; the walls, floors and furniture sink toward navy at night, the pet stays full colour.
  - Nothing covers the pet or the tabs: only the bed's headboard, the tub and the rugs lie behind the pet; everything else stands beside it.
  - `o` shows four poop in every room at the same spots (x 48 / 264, y 162 / 186); in the Grove the grass still draws in front of them.
  - Winter: Dec 5 already has snow, so drifting flakes in the Grove and none in the Kitchen, Bathroom, Bedroom or Games corner; back in the Grove the clouds, grass and snow move at once.
  - Catch started from an indoor room still shows that room behind the game (the Grove's sky is story 4, task 4.3).

  Furniture sits on the floor line y 147 (the top of the poop boxes; the pet stands in front of it). Boxes (x, y, w, h), each checked by a `static_assert` in `src/ui/interiors.cpp` against the tabs, the bars and the poop boxes:
  - windows 34,38,48,60 (left) and 238,38,48,60 (right);
  - Bedroom: shelf 246,54,58,32; bed 68,78,182,91 (headboard 92-227 x 78-146, behind the pet); rug 92,177,137,19;
  - Bathroom: mirror cabinet 36,40,44,56; tub 80,84,160,71 (behind the pet); mat 108,178,105,17;
  - Kitchen: table and bowl 34,99,50,48; fridge 240,60,44,87;
  - Games corner: toy box 32,110,52,37; ball 247,128,19,19; blocks 268,115,18,32; rug 86,177,149,19.

  Serial-verified (DEBUG_KEYS, panda; the layout was also checked in a scratch harness that runs the real `interiors.cpp` and `draw.cpp` through LVGL's software renderer with a grey stand-in pet, since the sim has no scene):
  - Heap (debug build): `objects built` 97076 -> 91752 B free, about 5.3 KB, of which about 4.7 KB is the 12 poop objects and about 0.5 KB the 4 backdrops. The largest block is unchanged at 38900. 15 room switches in a row (`]` and `[`, two presses hit an end) left free heap at 89964 B and the largest block at 38900: nothing is allocated on a switch.
  - Tree: each indoor tile has 5 children, child 0 is the 320x240 backdrop, the poop sit at indices 1-4, and all 4 are shown after `o`.
  - Fill calls for one full redraw (counted in the harness): Bedroom 60, Bathroom 68, Kitchen 43, Games corner 54 by day, 3 more at night (the stars). Each is culled against the clip area, and each room's pieces are culled as a group.
  - Frame time with the profiler on (`0`):
    - Grove idle: 22-23 ms per frame, 3.7 areas, about 25 frames a second.
    - Indoor idle: 11-24 ms per rendered frame (usually 16-19), 1 area, only 4-6 frames a second, since only the pet moves. In the baseline run (HEAD, snow on) the Kitchen idle was 22-27 ms with about 4 areas and 15 frames a second: the snow drifting over it, and the Grove's movers still being moved.
    - Room switch frames, 18 switches in two runs: 147-163 ms, mean 153.7 ms (Bedroom 148, 148; Bathroom 153-163; Kitchen 152-159; Games corner 147-150; Grove 154-163). Baseline with the placeholders: 155-177 ms, mean 162.8 ms.
    - A sky phase flip indoors repaints the shown room: every `[daynight] DEMO` line in a Kitchen or Games window shows one `full-screen refreshes` (3 phases in a window: 3), about 160-170 ms each.
  - Scenery (real clock, snow on Dec 5):
    - Grove `[rooms] scenery running ... particles 6`; to the Kitchen `scenery paused (room 3, particles 0)`; the Games corner, Bathroom and Bedroom stay paused; back `scenery running`, and `h` shows 5-6 particles again. `h` also shows the pass counter frozen indoors (2112 -> 2112) and a cloud's x frozen, and both moving again in the Grove.
    - A date change while indoors (`J` three times in the Kitchen: Jan 10 snow, Feb 5 hearts, Apr 10 petals) leaves 0 particles there, and 5 petals drift 5 s after returning to the Grove.
  - Catch from the Grove: the round runs and the pass counter keeps counting (the sun path). Dim mode (`Z` twice, then a key) in the Grove: 667 passes over the 19 s that held the doze and dim stages, so the scenery still runs when dimmed.
  - `DAYNIGHT_DEMO 1` (set temporarily, reverted to 0): the Kitchen saw all 8 phases in one stretch, the Games corner, Bathroom and Bedroom several flips each, with no crash and the tile tree intact afterwards.
  - The plain `bun upload` build (no flags) is on the board and boots (`crash=no`, backlight lit, boot room 2).

  Notes:
  - Not seen by a person: the real panel. The look above is from harness frames (day and night sheets: `/private/tmp/claude-501/s/239589102710/scratchpad/harness/day_sheet.png` and `night_sheet.png`, fixed sky colours 0x6DBC and 0x1082, a grey stand-in pet), not the board.
  - The floor line y 147 is a choice, against the Grove's horizon at 165: it is the top of the poop boxes, so wall furniture can stand on it and the pet stands in front. Move it (and the pieces' bottoms) if a lower floor looks better.
  - The bed and tub are the only pieces behind the pet. Their visible parts depend on the animal's silhouette; check them with a thin one (flamingo) and a wide one (panda).
  - The fridge and the table stand right at the poop columns (x 240-283 and x 34-83 against x 251-276 and x 35-60): the floor line keeps the poop in front of them, never on them.
  - `ui::roomChanged` is how the scenery follows the room; `ui.cpp` holds the flag so the desktop sim still links.
  - The debug keys left the panda with 4 poop, Hunger 25 / Thirst 30 (from the `N` then `D` edge) and 2 extra play points.
  - Not verified by serial: a touch tab tap in the winter Grove (the hook is the same one `]` uses), a slide (rooms switch instantly), and an indoor room in a heap-fragmented state after the picker.

- **Story 4:**
  - Each room's bar on the panel: Bedroom bedtime + BOOK, Bathroom bath + medicine, Kitchen meal + drink + snack, Games corner catch + memory + quick play, Grove the animals face at the right (the left 224 px stay empty until the stars, story 6.4), Grove while away call-home + animals.
  - The animals button's face for every animal (28 px in the 36 px circle), and that it changes after a swap.
  - "Not now" against "resting": by day the Bedroom's bedtime is pale cream with no ring, wiggles and the pet shows a sun; a well pet's medicine is pale and shows a heart; a DRINK just used in the Kitchen is grey with its blue ring filling. Check the pale look reads as "not now" on every room's floor, by day and at night.
  - The heart in "I feel fine" is the 12 px particle heart (`icon_p_heart`, the only heart picture): check it isn't too small in the bubble.
  - Bedtime in the Bedroom: the lamp right of the bed, the folded blanket bottom left, the blanket laid over the body with the headboard behind the pet, for a thin and a wide animal. A composite of the real pets and blanket from the sim over the harness's Bedroom looks right (`/private/tmp/claude-501/s/239589102710/scratchpad/harness/bed_sheet.png`, `bed_night_sheet.png`); the blanket hangs below the bed frame down to the pet's feet.
  - A catch round from the Games corner shows the biome's sky and ground, then the corner again with the pet in it.
  - No stuck pressed look on the catch button after a round (the bar hides mid-press; a hidden button drops its pressed state).

  Serial-verified (DEBUG_KEYS + POWER_NO_SLEEP, panda; the new `#` + digit key taps the shown page's n-th button through LVGL's real pointer path):
  - Build log, every hit box at least 56 x 44: page 0 `id 5 0-159 (160x44) id 6 160-319`; page 1 `id 3 0-159 id 4 160-319` (160x44); page 2 `widget 0-223 id 11 224-319 (96x44)`; page 3 `id 0 0-105 (106x44) id 1 106-212 (107x44) id 2 213-319 (107x44)`; page 4 the same widths for ids 7, 8, 9; page 5 `id 10 0-159 id 11 160-319` (160x44). Every room change logs its `[actionbar] page N` (rooms 0-4 = pages 0-4).
  - Kitchen: `#1` → `[care] meal` H19 → 100, then `[actionbar] id 0 rest step 0/24` and `look resting`; `#2` → `[care] drink` T20 → 70 and the DRINK ring stepping `1/24 … 15/24` over the next minutes; a second `#2` while resting → `[bar] press 1` and nothing else; `#3` snack → `[care] snack` (after `FFF`), or `[care] refused snack` when full.
  - Bedroom by day: `#1` → `[bar] 5 not now (sun)`, nothing else. Forced night (`N`): `id 5 look normal`, `#1` → `[play] mode 2` (blanket + lamp) and `#1` again closes it; after `b` (tuck-in) `id 5 look not-now` and `#1` → `5 not now (moon)`.
  - Bathroom, a sick pet (`D`, then `F` six times: sick after 2 h at Hygiene 0): `#2` → `[care] medicine` sick1 → sick0, then `id 4 look not-now`. A well pet: `#2` → `[bar] 4 not now (heart)`; `#1` → `[play] mode 1` (the bath, nav off), `#1` again ends it. `A` (sick) → `id 4 look normal`; call-home → `id 4 look not-now`.
  - Games corner: four quick plays ran kinds 0, 1, 0, 1 (butterfly, bubbles; the panda has the kick, never chosen). `#1` catch → `game from room 4`, `auto -> 2 (catch sky)`, `[play] mode 3`; the round caught 7, then `auto -> 4 (game end)`, `[actionbar] page 4`. `j` from the corner: memory ran with `auto -> 4 (game end), already there` (no switch).
  - Tucked in asleep (`N`, `b`), in the Games corner: `#1`, `#2`, `#3` each → `[play] corner button N: asleep, nothing starts`, no mode change.
  - Away: `A` in the Grove → `[actionbar] page 5`; `#1` → `[care] home`, page 2. School (`S`) → page 5; `#2` animals → `[heap] picker open`; `B` closes it; `#1` call-home → `at=home`, page 2.
  - Grove at home: `#1` → `[bar] debug tap 1: id 11, box 224,196 96x44` → `[heap] picker open`. Swap round trip with the new `-` key (previous species) and `s`: `[swap] now duck`, `[swap] now panda`, `[heap] swap` 75532 / 75432, no crash (the face is rebuilt on each swap).
  - Grove idle frame time with the profiler (`0`), with the animals face on the bar: 22.9-26.3 ms per frame, 4.0-4.5 areas (story 3: 22-23 ms, 3.7 areas). The bar's objects never showed among the costly draws. The profiler's own hooks allocate, so that capture's heap lines run about 7 KB low.
  - Heap (debug build): `controls` 100372 → `action bar` 89144 (12 buttons, 11.2 KB) → `animals face` 88136 (1.0 KB) → `objects built` 85196, against 91752 after story 3: the paged bar costs about 6.6 KB more than the six-button bar. The largest block at `objects built` is 34804 (was 38900). `h` before and after 20 room changes: 82944 / 31732 both times, so a room change allocates nothing.

  Notes:
  - The animals button sits on both Grove pages (one object, moved on the page switch): `ActionDef.pages` is a bitmask (`actionbar::onPage(p)`), not a single page.
  - `playmenu.{h,cpp}`, `Mode::Menu` and `MENU_IDLE_MS` are removed, along with the sim's `--play-menu`. The `PlayCatch` / `PlayMemory` / `PlayQuick` texts stay in the table, unused.
  - The context button's text ids (`CtxHome` …) stay; only the `L` debug key prints one.
  - Bubbles: a sun means not bedtime yet; a moon means already tucked in (the task lists the sun only for "outside the night window"); a heart means "I feel fine". The games corner's sleepy bubble keeps its moon + "sleeping" text.
  - "Not now" mixes toward cream (`theme::NOT_NOW_PALE`): the bar has no strip of its own to mix toward.
  - The picker still fragments the heap: after one open and close the largest block was 16372, with 82 KB free (story 1 noted the same, 38.9 → 21.5 KB).
  - `docs/screens/home.png` still shows the old six-button bar. The README's top row dropped `play_menu.png` (the panel is gone); the file is left in `docs/screens/`, unreferenced.
  - Not verified by serial: a real finger (all taps were synthetic `dbgTap`s; they don't set the held-finger state, so the BOOK hold was not tested on this bar and the bath was ended by a second press, not scrubbed).
  - The debug keys left the panda at H100 T50 F100 C50, no poop, well and home (an `A`/`H` round trip after the sick test), and gave it a few play points.
  - The plain `bun upload` build is on the board at the end. It boots (no crash signature) with `objects built` 91424 B free, largest block 38900, `first frame` 90496; the panda is at H99 T48 F99 C50, no poop.

- **Story 5:**
  - The wish bubble: tap a drink or food wish and the Kitchen shows, with the room's name in the badge; a ball wish leads to the Games corner and a soap or medicine wish to the Bathroom. Check the target feels right: the whole cloud body (not the dots), so a tap on the cloud over the pet's face is a shortcut, not a hop.
  - The meters: tap each of the four, and a tap in the gaps between them (the touch areas are gapless). The name, age and badge do nothing.
  - A bubble never covers an arrow tab. The thought cloud keeps x 32-288 and flips to the head's left (its connector dots mirrored) when its right side would pass the right tab. A speech bubble does the same in the tab band y 86-142, and when neither side fits it sits above the band (a kid-sized pet with a long text). Check these with a hopping or dancing pet, and a baby or kid with a wish.

  Serial-verified (DEBUG_KEYS + POWER_NO_SLEEP, panda; the new `*` + digit key taps through LVGL's real pointer path):
  - Drink wish, forced with `N`, `D` (morning appetite) and `f` (Hunger 100, Thirst 30), then `z`: in the Bedroom `[bubble] wish drink`, the tap at 215,86 logs `shortcut wish drink -> 3`, `[rooms] 0 -> 3`, `[actionbar] page 3`. `i` before and after: H100 T30 F98 C50 both times, nothing drunk. A second tap in the Kitchen: `shortcut wish drink: already in 3`, no move.
  - A wish showing in the Kitchen and the Grove: `<` and `>` still log `tab -> 2` and `tab -> 3`: the tabs stay above it.
  - The tap at 215,86 reaches the wish object, not the pet hit object under it: no `[play] trick` line.
  - Daydream (all needs up after `d`, `z`): `[bubble] dream 1`, a tap on the cloud centre (215,85) logs no `shortcut` line, the room stays 3, and `[play] trick wink`: the press fell through to the pet's own tap, as it did before. After `y` (a speech bubble) `*0` logs `no thought bubble shown`: there is no target.
  - Meters from the Grove, taps at x 135, 187, 239, 292 (y 17): tummy → 3, drink while in 3 → `already in 3`, fun → 4, clean → 1, fun → 4, drink → 3, clean → 1, tummy → 3. `i` before and after: H100 T79 F98 C50 both times. The name (30,17): only `synthetic tap`, no `shortcut`, `i` unchanged.
  - Bath (`c`): `[play] mode 1`, `nav off`; the fun and tummy meters log `shortcut meter fun ignored: nav off` and `... tummy ignored: nav off`, and the room stays. After `c` again: `nav on` and the fun meter moves to 4.
  - 15 shortcuts in a row (rooms 3, 4, 1) allocate nothing of their own: free heap fell 82324 → 81700 B and the largest block 31732 → 30708 over the run, but a capture with no taps at all, only the first daydream, fell the same (82800 → 81456, 31732 → 30708).
  - Heap (debug build): `controls` 98988 (story 4: 100372), `objects built` 83840 B free against 85196, largest block 32756 against 34804: the wish touch target and four meter areas cost about 1.4 KB (5 objects, ~270 B each). `first frame` 82.8-82.9 KB, largest 31732.
  - The speech bubble's placement is logged in a debug build: `[fx] bubble 2,58 151x28 tail right (head 156,85 half 37)` for the kid-stage panda's long text (`y`): no side fits between the tabs at the head's height, so it sits at y 58, above the band (it used to sit at y 79, over the left tab).

  Notes:
  - The wish bubble is the thought cloud in `anim/engine.cpp` (`s_thought`), not an `fx` object: `fx` only does the speech bubble, the particles and the banner. The cloud and the touch target are built in `engine.cpp` (`anim::buildThoughtTap`, created after `pethit::build`), and `showThought` got a defaulted `tappable` argument so the sim's call is unchanged. The cloud box is now 112 px wide, so its mirrored dots fit.
  - The press, not the release, takes the shortcut (like the tabs). The target is the cloud body, 104 × 76 px at (cx-52, cy-34); the cloud is only tappable while it shows a wish. A press while a cuddle session is open is ignored (`shortcut wish ... ignored: a cuddle is going on`): on the resistive panel a rub that lifts and presses again over the cloud must stay a cuddle. Not exercised by serial (the synthetic tap holds still).
  - The meter areas are gapless: slot 46 px plus half of the 6 px gaps, x 109-161, 161-213, 213-265, 265-320 (the last runs to the screen edge), y 0-33 (34 px). They are screen children above the bar: LVGL looks into a parent's children only inside the parent, and the bar ends at y 25. The first starts at x 109, past the left cluster's end (x 106), so the name, age and badge never overlap one.
  - `rooms::goByChoice(i)` is the tab's "go and flash the room's name" step, now shared with the shortcuts. `shortcutTo` in `main.cpp` is the one gate: `navAllowed()`, already there, then go. The ignored cases are logged too, so "did nothing" can be told from "the tap never arrived".
  - Not verified: the cloud's flip itself on the board (the pet's head never gets near x 236 at rest; the sim, with the head anchor shifted by a temporary hack, shows the flip, the mirrored dots and the clamp), a real finger, the Play and Clean wishes (the mapping is a three-way choice in `onWishTap`; forcing them needs hours of decay), the medicine wish (`A` then `H` cures the pet), the egg screen hiding the meter areas (`hud::setVisible`; `E` would reset the child's pets), and a wish tap during a rub.
  - The sim: `pet_view_shim.cpp` gained `petHeadAnchor` (engine.cpp calls it to mirror the cloud about the head). `sim:shots` and the plain `bun run sim` still build.
  - The plain `bun upload` build is on the board at the end. It boots (no crash signature) with `objects built` 89800 B free (story 4: 91424), largest block 38900, `first frame` 89052 (90496); the panda is at H99 T77 F97 C50, no poop, well and home.

- **Story 6:**
  - The Grove's star strip on the panel, by day and at night: four stars left of the animals button, gold with a cream face and the full-colour bowl / ball / soap / moon, or cream with a grey outline and a faded picture; the flower mark at the third star's top right. The sim shows it (`bun run sim -- --page 2 --stars 5`, `--night`, `--star-sparkle 2`); check it reads on every biome's ground.
  - A meal in the Kitchen: three small stars rise from the pet with the hearts. A second meal on the same day: hearts only.
  - Earned while the Grove is shown (a cuddle session or a tuck-in there): the slot twinkles for about a second.
  - A real finger on each star: the Kitchen, the Games corner, the Bathroom, the Bedroom, with the room's name in the badge. Nothing while bathing, at school or at grandma's.

  Serial-verified (DEBUG_KEYS, panda; new keys `@`+digit star tap, `+` good-care day, `%` bath scrub, `i` prints `[grove]`):
  - First boot: `[grove] no record -> fresh`, then one `[grove] <species> day=20792 stars=0x0 good=0 lvl=0 reveal=0 ... (boot)` line per animal.
  - Kitchen `#1` (a taken meal) → `[grove] star tummy: earned` and `panda ... stars=0x1 ... (star)`. A second taken meal (`F` `F` `f`) → `star tummy: already today`, no pop.
  - Bathroom `#1` (bath), `%` (scrub) → `star clean: earned` before `[play] bath complete`, `stars=0x5`. The bath's own completion had not been reached by serial before (story 4 ended it with a second press).
  - In the Grove: `i` → `bar stars 0x5`. `@4` → `[rooms] shortcut star bedtime -> 0`, Bedroom; `@1` → `shortcut star tummy -> 3`, Kitchen.
  - Swap `-` to the duck: `duck ... stars=0x0 (swap)`, `bar stars 0x0`. `p` in the Grove → `star fun: earned, pop + slot sparkle`, `stars=0x2`; again → `already today`. `s` back: `panda ... stars=0x5 (swap)`, `bar stars 0x5`.
  - Reboot (`--reset`): `panda ... stars=0x5`, `duck ... stars=0x2 good=1`. Dark sleep (built without POWER_NO_SLEEP, `Z` three times, woken by BOOT): the counter, last written at 1 min, read 3 min at the next reset: only the dark entry's save wrote it. The stars stayed.
  - Offline (`-DDEBUG_OFFLINE`, the real record): boot logs `panda day=20792 stars=0x5`, the calendar day carried by the day clock, not a small counter day. `N` then `D` → `[care] morning appetite`, then `panda ... (wake)`, scored at the wake transition. `f` → `star tummy: already today`. Duck `v` (catch 3) → `star fun: already today` at the round's end (the `gameFinish` hook). `s` back: `panda ... stars=0x5`.
  - Frame time, Grove idle with the profiler (`0`), bar on / off (`4`) in one run (a night scene): 26.7-33.7 ms on, 26.3-31.5 ms off, 26.9-30.3 ms on again (4.0-5.1 areas). The widget never showed among the costly draws. The frame time is the same with the bar hidden. The rise over story 4's 22.9-26.3 ms was not isolated.
  - Heap (debug build): `action bar` 87444 → `star widget` 87116 B (one object, 328 B); `objects built` 83168 (story 5: 83840), largest block 32756 (unchanged); `first frame` 82268, largest 30708 (story 5: 31732). The `grove` NVS handle is about 300 B (`controls` 98988 → 98684, before the widget exists). Nothing per frame:
    - 135 s in the Grove with the widget shown, no profiler: `first frame` 82040 → `minute` 80684 → `minute` 80684. The first drop is the same one-off drop as in story 5.
    - Two swaps bracketing an earn, a twinkle and `+`: 80672 → 80592.
  - Plain build: widget 340 B, `objects built` 89216 (story 5: 89800), largest 36852 (38900), `first frame` 88312 (89052).

  Notes:
  - Design deviation (D13): the record also holds the day clock (`grove::DayClock`, 12 B: anchor day, the counter and minutes into that grove day when the clock was last known, the last day fed), so it is 84 B: `{magic 'G', ver 1, pad[2], poweredOnMin, DayClock, GroveState[8]}`. `grove::dayNow` never returns a day below the last one fed. Without a clock it counts whole days of powered-on time from the last known grove day, so a boot without network time after calendar days no longer falls back to small counter days. Before any clock it uses `noClockDay`. A returning clock resumes the calendar. Native tests cover these cases, plus three stars and then an offline boot, credited once after 24 h.
  - Scoring also runs whenever the fed day changes (the minute tick). Without a clock there is no wake edge, so this is what closes a day.
  - The pictures are the need pictures re-cut at 14 px by `tools/ui_icons.py` (`icon_star_bowl/ball/soap/moon_14`, +2.3 KB flash). The stars themselves are drawn shapes. An earned star has a cream face behind the picture; without it the yellow moon was lost on gold.
  - The star pop is three `fx` star particles rising from the head. It fires before a bath's or a game's own bursts (the pool has 8 slots; extras are dropped). The slot twinkle is drawn inside the widget: fx particles live on the overlay, under the bar.
  - `+` writes a good-care day directly (with the reveal pending) and changes no day number. Story 7 can use it.
  - The first offline day ends at the wake time, as with a clock: the day clock keeps the minutes into the grove day. So it can be shorter than 24 h after the last clock reading. Later offline days are 24 h of powered-on time.
  - Not verified by serial:
    - a real finger;
    - a cuddle session and a tuck-in earning a star: not run. A tuck-in on the panda would make a third star, which would credit a debug-made good-care day tomorrow;
    - a day change and a credit on device: they need a real wake time or 24 h powered on. The native tests cover them (`dayNow`, three stars and then an offline boot);
    - the real Games corner and bedtime-lamp buttons: their hooks sit next to the ones the debug keys use.
  - The debug keys left the panda with the tummy and clean stars today (not a good-care day). Its needs are about H100 T80 F42 C45 with no poop, after three `F` hours, the forced morning appetite, a meal and drinks. The duck has the fun star and a debug-made good-care day with its reveal pending (from `+`). Story 7's banner will play for it once.
  - The plain `bun upload` build is on the board at the end. It boots (no crash signature), and its `[grove]` lines match the above.

- **Story 7:**
  - Each biome's full grove (8 flowers, pond, swing, treehouse) on the panel, by day and at dusk / night: the treehouse with its own trunk and ladder at the left back, the swing between the pet and the right tab, the pond in the right corner below the tab, the flowers in the front strip. Nothing covers the pet, a poop, a tab, the top bar or the action bar. The look-check PNGs (scratch harness: the real `ui::buildScene`, rig and top bar, stand-ins for the tabs and the bar; not in the repo, and the scratchpad may be cleared): `/private/tmp/claude-501/s/239589102710/scratchpad/g7/day_sheet.png`, `/private/tmp/claude-501/s/239589102710/scratchpad/g7/night_sheet.png`, `/private/tmp/claude-501/s/239589102710/scratchpad/g7/misc_sheet.png` (night, dusk, the reactions), `/private/tmp/claude-501/s/239589102710/scratchpad/g7/g_giraffe.png`.
  - The grass and reeds sway in front of the swing's legs and the pond; the pet stands in front of everything.
  - The pond darkens with the sky at night (its water is `SKY_COLOR`, with a lighter rim). The wood, leaves and petals sink toward navy at dusk and night; the hut's window glows.
  - The reveal banner reads "Je tuin groeit! Een schommel!" on one line (EN "Your grove grew! A treehouse!"), and the sparks land on the unlock.
  - A real finger on a dark screen with a reveal pending: the screen lights, the tap presses nothing, the banner shows (`[grove] reveal ... (waking tap)`).
  - 7.3 is open: the maintainer tunes the positions on the panel (see the notes).

  Serial-verified (DEBUG_KEYS + POWER_NO_SLEEP, duck; the synthetic taps count as the child's finger, `+` for good-care days):
  - Boot with the panda (good 0): `[grove] unlocks lvl=0 flowers=0`. `-` to the duck (good 1, reveal pending since story 6): `unlocks lvl=1 flowers=1`, no reveal until a tap. `|` (the probe tap) → `[grove] reveal duck good=1 unlock=flowers (touch): banner "Je tuin groeit! Bloemen", burst now`, `reveal=0 (revealed)`, `reveal burst flowers at 16,188`.
  - `+` steps: `lvl=1 flowers=2`, `lvl=2 flowers=3` (pond), `flowers=4`, `lvl=3 flowers=5` (swing), `6`, `7`, `lvl=4 flowers=8` (treehouse).
  - Pond (3): `]` to the Kitchen, `<` (tab): the room changes at the press, so the reveal played in the Grove, `burst now`, at the pond (300,175). Swing (5): `>` from the Grove → the reveal played in the Kitchen, `burst when the Grove shows`; `<` back → `reveal burst swing: the Grove is shown`, at 260,133. Treehouse (8): the same, burst at 48,99.
  - Reboot (`--reset`): `duck ... good=8 lvl=4 reveal=0`, no reveal line. `+` (good 9, pending), then about 67 s untouched: nothing. The next tap (`|`) → `reveal duck good=9 unlock=flowers`, once.
  - Dark wakes (DEBUG_KEYS without POWER_NO_SLEEP): `+` (good 10), `Z` three times → dark; a BOOT wake (`--boot`) → `[power] wake boot`, lit, and no reveal for 16 s, until `|` → the reveal. `+` (good 11), `5` (the next BOOT wake counts as a waking tap), `Z` x3, BOOT → `[power] wake touch`, then `reveal duck good=11 unlock=flowers (waking tap)` on the first lit pass, then `[power] wake tap released`.
  - Frame time, Grove idle with the profiler (`0`), at the real NIGHT phase with fireflies, the duck in one run, the unlocks hidden and shown with the new `^` key: hidden 26.2-30.0 ms avg (mean of four 2 s windows 28.7), shown 28.6-35.0 ms (31.9; the 35.0 window had an 82 ms frame). So the full grove costs about 3 ms a frame here. The treehouse object is the only unlock among the costly draws (0.5-0.9 ms/frame, ~1.5-2 draws a frame): the birds and clouds cross its hut and canopy, the fireflies and the grass cluster its trunk. Earlier, with `POWER_NO_SLEEP`: the duck's full grove 28.5-31.8 ms, the panda's empty grove 25.7-29.4 ms.
  - Heap, plain build against the story-6 plain build on the same board: `lvgl display` → `scene objects` 16212 → 17532 B (the four objects, about 1.3 KB); `objects built` 89240 → 87892, `first frame` 88332 → 87000. The largest block at `objects built` went from 38900 to 36852, and at `first frame` from 36852 to 34804. Nothing per frame: the debug build held 79176-79236 B free through the eight `+` presses, three reveals and their bursts.

  Notes:
  - Layout (7.3, first pass; every y is relative to the horizon, 165 in all seven biomes, so the numbers are for 165). Forbidden boxes: the pet x 85-234 y 34-193, the tabs x 0-31 / 288-319 y 86-141, the poop x 35-60 / 251-276 y 147-192, the top bar y < 26, the bar y >= 196. D9's treehouse (x 4-80) and swing (x 244-312) both crossed a tab, so:
    - treehouse: trunk centre x 70 (trunk x 65-74, between the left poops and the pet), platform and hut at y 67-44, roof to y 32, canopy x 14-81 y 32-71: all above the left tab;
    - swing: centre x 260, beam y 97, feet at x 236 / 284, y 169, seat y 135-138: between the pet and the right tab, the seat above the upper right poop (which sits between its legs);
    - pond: centre 300, 175 (horizon + 10), 39 x 15 (x 281-319, y 168-182): right of the right poops, below the tab;
    - flowers: x 16, 296, 241, 6, 284, 26, 308, 247 in the order they appear, feet at horizon + 27..29 (heads y ~183-189): left of the left poops, between the pet and the right poops, right of the right poops;
    - the ball spot (story 8): 73, 183 (a ~20 px ball at x 63-83 y 173-193, in front of the trunk's foot).
  - One biome layout: the savanna (giraffe) puts the pond at horizon + 17 (y 175-189), in front of the right acacia's foot (y 172) rather than over it; the right flowers then stand on its bank. The giraffe's two acacias were already mostly behind the tabs.
  - Decor: the birthday cake (4,148) is below the treehouse canopy and left of the trunk, clear. The pumpkin (282,168) overlaps the pond (it is drawn in front of it). The bunting / lights string (y 28-56) hangs in front of the hut's roof and canopy.
  - The giraffe and the groundhog are checked too: the registry has seven animals.
  - The unlocks hide with the trees and grass in game mode (`ui::setScenery`).
  - Night look (not in the design): the wood, leaves and petals dim toward navy at dusk and night, and the hut's window glows all night. So story 8's "the window lights up" reaction only shows by day.
  - Past 8 good-care days nothing new appears, but each credited day still gets the reveal; it names the flowers ("Je tuin groeit! Bloemen") and sparkles the eighth flower.
  - The deferred burst is polled (`revealBurstTick`): it plays once the Grove is current, lit, in Normal mode and the unlock shown, so a game's move to the Grove's sky or a dark wake's move does not use it up. Not traced through a real game on the device.
  - New debug keys: `5` (the next BOOT wake from dark counts as a waking tap) and `^` (hide / show the unlocks for a frame-time A/B). The synthetic taps (`<` `>` `|` `#` `@` `*`) count as the child's finger for the reveal.
  - The reveal's check is level-triggered (a finger down now: `s_touchDown`, or `s_swallowTouch` for the waking tap), not a "touched since lit" latch, so an unattended schedule wake can never play it. It waits for a growing-up party to finish. The banner has no burst of its own: six sparks go to the unlock (the pool has 8).
  - The unlocks are not clickable yet (story 8). `grove_view::react` (sway, ripple, lit window, wiggle) runs at the reveal, and story 8's taps can call it; `rect` / `flowerRect` / `ballSpot` give the boxes.
  - Not verified by serial:
    - a real finger, and a real dark-screen waking tap (the BOOT wake classified as a touch stands in: the shortest possible tap);
    - a schedule wake left untouched (the BOOT wake above takes the same lit-without-touch path);
    - a credit by a real day change (story 6's native tests cover the credit; `+` stands in);
    - the panel look of anything above.
  - The board's records after the checks: the duck has 11 good-care days (reveal played), the fun star today; the panda 0 good-care days with the tummy and clean stars today, its needs as before (H94 T71 F38 C45, no missed bedtime, no morning appetite fired; a forced night (`N`) was on while it was active at the end of one run, until the next reset); the other five 0. The panda is active.
  - The plain `bun upload` build is on the board at the end. It boots (no crash signature), and its `[grove]` lines match the above.
- **Story 8:**
  - The resting ball in the grass (panda, cheetah, every `CAP_KICK` animal): a 20 x 20 ball at 73,183, in front of the treehouse trunk's foot, under the left poops; it hides while the kick runs. The kick's own ball still rolls in from the right (the existing choreography); whether a ball that leaves the grass and another that rolls in from the edge reads well is for the panel.
  - The visits on the panel: the two hops there and back, the swing's sway at the seat (reach 24, so the seat stays visible beside the pet), the pond's crouch, O mouth and splash sparks, the treehouse's look up and wave with the ear and tail flicks, and the unlock's reaction (sway, ripple, lit window) as the pet arrives. The look-check PNGs (scratch harness: the real Grove tile, rig, ball and visit poses; not in the repo, and the scratchpad may be cleared): `/private/tmp/claude-501/s/239589102710/scratchpad/s8/visit_sheet2.png` (cheetah rest, mid-hop, swing, pond; duck treehouse with the window lit, pond; panda swing, rest with its ball), `/private/tmp/claude-501/s/239589102710/scratchpad/s8/swing_sheet.png`, `/private/tmp/claude-501/s/239589102710/scratchpad/s8/visit_sheet.png`.
  - A real finger on the ball, each unlock and a flower (the hit boxes below), and a show-off trick in the Grove on the panel.

  Serial-verified (DEBUG_KEYS + POWER_NO_SLEEP; the new `~` keys tap through LVGL's real pointer path):
  - Ball (8.1), on the panda with a forced day and the no-star mode (`~9`), because the cheetah is unstarted and a fun star would be the panda's third today (a good-care day): `~0` → `[grove] press ball`, `[play] grove ball: kick (Fun 28 -> 53, weight 24)`, `[grove] ball hidden`, then `ball resting in the grass` once the kick ended; again 53 → 78. The star path ran (`star 2: DEBUG no-star mode, not earned`). At the real night (asleep): `grove ball: asleep, no kick` and the sleepy bubble.
  - The duck: `[grove] ball none for this animal at 73,183` on the swap, `~0` → `debug tap ball: not shown`. The panda back: `ball shown for this animal`.
  - Quick play never kicks: five Games corner presses (`#3`) → `quick play kind 0, 1, 0, 1, 0` (never 3).
  - Visits (8.2), on the duck (good 11, every unlock), the positions from `petHeadAnchor`: swing `reach +24`, `arrived: head at 190,107 (start 163,107)`, `done: head at 163,107`; treehouse `reach -48`, `arrived 114,105`, `done 163,107 (start 163,107)`; pond `reach +48`, `arrived 212,112`, `done 163,108 (start 163,108)`, twice. Fun 63 → 88 on the first visit (then 88 → 100), weight -1 each, `star fun: already today` (the duck had it). Every visit ended on its start spot.
  - Cut short (one check a pass; the pet snaps home): the room changed (`>` mid-swing: `cut short (room changed): head at 190,108`), a mode started (`c`, the bath: `cut short (a mode started)`, then `back on its spot: head at 163,107 (start 163,106)`), eating (`f` mid-treehouse: `cut short (eating)`, then `back on its spot: 162,107 (start 163,108)`; the 1 px is breathing). A pet tap during a visit (`~5`) pressed nothing: the pet's hit object is off while it visits.
  - Asleep: `N`, `b` (tuck-in), `~2` → `[grove] tap pond: asleep, the pond only reacts`. Flowers: `~1` → `tap flower 0: wiggle`.
  - Show-off (8.3), the panda (knows flip, dance, wink, bow): forced day, fed, left idle in the Grove → `[play] trick wink`, `[play] show-off in the Grove (65 s after the last touch)`. In the Kitchen, happy, for about 130 s: no trick. A pet tap (`~5`) in every room: Kitchen wink, Games corner wink, Bathroom wink, Bedroom dance, Grove flip.
  - Frame time during a visit (the `[rig] visit` line, duck, forced day, Grove), each against the idle of its own run: swing 89 frames, 34.9 ms/frame avg, renders avg 29.4 ms, max 69.8, and treehouse 32.0 ms/frame, renders 28.3 / max 65.0, in a run with the clock unknown (idle 14-19 ms avg); pond 47.4 and 43.8 ms/frame, renders 40.1 / 37.1, max 81.1 / 77.9, in a run with the clock known at 20:14 (idle 23-31 ms avg). The baseline moved between the runs, so the pond's extra cost (its splash) is not separated from that. The kick from the grass (panda): 31.4-35.0 ms avg, max 94 ms.
  - Heap: a one-time few hundred bytes on the first use, flat on repeats (debug build): the first swing 79252 → 78824, the first pond 78964 → 78636, the first treehouse 78536 → 78308 (a meal overlapped); the repeat pond held 78636 → 78636, and 78308 stayed flat for the last minute through a tuck-in, the asleep pond and a flower. Plain build against story 7's on the same board: `lvgl display` → `scene objects` 17532 → 18120 B (the ball image, +588); `objects built` 87892 → 87248, `first frame` 87000 → 86344; the largest block 36852 / 34804, unchanged.

  Notes:
  - Interruption rules: a visit is cut, and the pet snaps home that pass, when the pet leaves home, a mode starts, the room changes, it eats, a play (kick) starts, it is cleaned, falls asleep (night, doze, nap), gets sick, a party starts or it is hidden. A swap, `setVisible(false)` or a trick clears it inside `pet_view`. A kick cancels a visit (kick > visit). During a visit the loop writes no tic or emotion, and the eyes look at the unlock while it plays.
  - Hit boxes: the treehouse is its hut (above the trunk's top) or the trunk ±10 px, not its whole canopy box; the swing its box; the pond its box plus 8 px; the flowers within 8 px of a flower, but never inside the pond's box (the first board run hit flower 6 on the pond's bank at the pond's centre; the pond now wins). The ball has 12 px extra around its 20 px. The overlay passes presses through; the pet's own hit object sits above the Grove tile.
  - A refused visit makes only the unlock react (`[grove] tap <u>: <why>, the <u> only reacts`); flowers always only wiggle and give nothing.
  - The reach is half the way from the pet's centre to the unlock, at most 48 px (24 for the swing: further, the pet covers the seat and its sway), and the pet's box stays 2 px inside the screen.
  - The show-off waits while a daydream or wish bubble shows; with the daydreams cycling, the panda's came at 65 s. It re-arms on any touch, a debug key included.
  - New debug keys: `~0`..`~5` (ball, first flower, pond, swing, treehouse, the pet's middle) and `~9` (the no-star mode); the `i` key also prints `[play] <sp> pts= books= tricks=`.
  - Mishap during the checks: one key list swapped `-` from the duck to the cheetah, which started its egg (warmth 38 from the synthetic taps). A temporary debug key put the duck back and reset the cheetah's life record to unstarted (written; the next boot listed `cheetah kind0 ... warm0`); the key is removed from the code. Its care slot kept a `last-seen` write from that swap.
  - Not verified by serial:
    - a fresh fun star from a kick or a visit: the brief's "fun star earned" check did not literally pass (the duck already had it today, the panda ran in the no-star mode); only that `earnStar(STAR_FUN)` is reached, the same call as quick play's;
    - a kick cancelling a visit: no animal on this board has both a ball and unlocks;
    - the ball hidden while away, at school, in a game or on an egg (only "hidden while the kick runs" and "none for the duck" were traced);
    - the show-off's doze gate (every capture was a `POWER_NO_SLEEP` build);
    - the cheetah (unstarted on this board): the kick ran on the panda;
    - a real finger, and the look of anything above on the panel;
    - the profiler key (`0`) during a visit: the `[rig] visit` line stands in;
    - a visit cut by sickness, a party, the doze or a call away (only room, mode and eating were traced).
  - The `[life] care` style counters rose with each kick, quick play and visit, even in the no-star mode (panda sporty 33 → 36, duck 10 → 16).
  - The board's records after the checks: the panda is active, H100 T78 F100 C45, no poop, weight 18 (25 before the kicks and quick plays; the range is 10-40), the tummy and clean stars today (0x5), 0 good-care days, tricks 0x0F, 77 points, 6 books. The duck: H100 T80 F100 C70, 2 poops, weight 23 (before: H99 T95 F100 C100, no poop, weight 30), the tummy, fun and bedtime stars today (0xB: three stars, so this day is credited at the next scoring, good 11 → 12), 11 good-care days. The other five: unstarted, 0. Forced day / night were RAM only. The plain `bun upload` build is on the board at the end (no crash in a 40 s boot capture).
