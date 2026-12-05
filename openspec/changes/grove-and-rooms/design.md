# Design

## Context

See proposal.md for motivation and scope. Current state on `main`, with every earlier glow-up change archived:

**Scene**
- `ui::buildScene` creates one scene root (`ui::sceneRoot()`).
- The root holds, in order:
  - the sky/ground layer and the sun or moon;
  - a trees layer and the season decor layer (`decor::build`);
  - clouds, birds, fireflies, a butterfly;
  - poop and the grass layer.
- `main.cpp` adds the following to the same root:
  - the pet (`pet_view`, the one pet writer) and the foreground pool (`anim::buildForeground`);
  - the kick ball and the kite;
  - `play-and-games`' pet hit object, sponge, blanket and lamp.

  The top bar (`hud`) and the action bar (`actionbar`) sit on the screen above it.
- Biome data (`Biome` in `src/species/species.h`) holds the palette, grass, stars, trees with an optional `treeDraw`, and fireflies. Five of six biomes have `treeDraw = nullptr`.

**Controls**
- `actionbar` is one list-driven bar of 1–6 actions, addressed by action id. It has `setIcon`, `setLatched`, need-pacing's `setRest`/`nudge` rest ring and `setVisible`.
- Today's list has six actions: FEED, DRINK, PLAY, CLEAN, BOOK and the context button (house, medicine, moon or treat).
- `hud` is the top bar: the name, an age line, a badge pill ("school") and four meters in 46 px slots. Every part of it is non-clickable, so taps fall through to the scene.

**Effects and power**
- The wish bubble (`books-tricks-wishes`) shows the lowest need's fix as a picture.
- Tapping the pet performs a random learned trick.
- `fx` owns the particle pool and the season's ambient drift.
- `power-saving`: doze, then dim at 5 fps, then dark light sleep, with a save before sleep. The schedule wake lights the screen at wake time, at bedtime and at the end of school.

**Limits**
- The LVGL migration measured a busy scene at 33–37 ms per frame, with full-scene redraws at 50–100 ms max.
- About 105 KB of heap is free with WiFi off; the largest block is about 16 KB.
- `include/lv_conf.h` has `LV_USE_TILEVIEW 0`.
- The rules in `docs/architecture.md` §6 apply throughout: one pet writer, objects created once, culled custom draws, and no opacity or transform styles on any widget with children.

## Goals / Non-Goals

**Goals:**
- Every room is reachable with taps alone, and every need is one shortcut away from the room that fixes it.
- No allocation on room change: everything is built at boot.
- The grove looks exactly like today's scene until something unlocks. Every unlock works in every biome with no edit to biome data.
- The grove is somewhere to play: the ball, visits to unlocks, and show-off tricks.
- Grove rules are pure and hardware-free, so the "never lose progress" and "credit once" rules are checked by `bun native`.

**Non-Goals:**
- Finger-tracking room drags, where the room follows the finger.
- Per-room poop rules, or different needs per room.
- Different interiors per animal. The house is the same for everyone; the grove is the animal's own.
- New pet art. Visits and show-off tricks reuse the rig's motion.

## Decisions

### D1. Rooms are a tileview; the pet lives on an overlay above it
`ui::buildScene` creates a horizontal `lv_tileview` with five tiles. The current scene tree becomes the children of the Grove tile, at the same coordinates, including the decor layer. The other tiles each get a backdrop object.

Everything that must not slide goes on an overlay container above the tileview:
- the pet and the foreground pool;
- the kick ball and the kite;
- the pet hit object, the sponge, the blanket and the lamp;
- the wish bubble;
- the arrow tabs and the dots.

The controls stay above the overlay. Pop-ups stay on `lv_layer_top()`: the picker, games and the banner.

The overlay is a plain container:
- It is not clickable, so a press outside its clickable children falls through to the tile below. That is how the grove's unlocks and ball receive taps.
- It has no opacity or transform style (§6 rule 12).

The tileview's own drag scrolling is turned off with `lv_obj_remove_flag(tv, LV_OBJ_FLAG_SCROLLABLE)`. Rooms change only through `rooms::go(i, anim)`, which wraps `lv_tileview_set_tile_by_index`. It is called by the arrow tabs, the shortcuts (D7), the automatic moves (D8) and, if story 9 ships, the swipe detector.

*Alternatives:*
- `lv_screen_load_anim` between five screens: two screens are alive during the animation, the pet would have to be re-parented on every change, and five object trees would sit in memory.
- One scene whose backdrop callback switches on a room id, with a hand-made slide: this rebuilds what the tileview's scroll animation already does.
- Letting the tileview scroll with the finger: every frame of a drag would be a full redraw, and it would capture taps meant for the grove.

### D2. Navigation: tabs first, one rule for when it rests
**Tabs.**
- Each tab is a 32 × 56 px pill at the screen edge, at y 86–142. It shows a chevron and the neighbouring room's icon: moon, soap, house, bowl or ball.
- The end rooms show only the inward tab.
- The dots sit centred at y 30, just below the top bar.

**When navigation rests.** `navAllowed()` is one predicate. It is false when:
- the interaction mode is not Normal: bath, open bedtime blanket and lamp, catch or memory;
- the active animal is an egg;
- the pet is away or at school.

While it is false, the tabs are hidden and every shortcut does nothing.

A tucked-in, sleeping pet does **not** rest navigation. `care-rules` lets the child give a meal at night (the pet eats and falls asleep again), and medicine stays possible, so the Kitchen and Bathroom must stay reachable.

**Swipe (optional, story 9).** If the tabs work well on the device, a swipe can be added later. It would use a full-screen, non-visual world-input object at the bottom of the overlay:
- `|dx| ≥ 60` and `|dx| > 2|dy|` on release moves one room.
- Drags that start on the pet, the sponge, the blanket, a control or a grove unlock never move the room, because those objects sit above the world-input object or take the press first.

If the swipe proves unreliable on the resistive panel, it is not shipped. Nothing else depends on it.

### D3. One action bar with pages
`actionbar` gains pages instead of separate bar instances:
- Each `ActionDef` gets a `page` field.
- `actionbar::build` lays out each page's buttons evenly across the full width, in list order. Each button's hit container tiles that page's share of the row.
- `actionbar::setPage(p)` shows one page's buttons and hides the rest.
- Ids stay global, so `setRest`, `nudge`, `setLatched` and `setIcon` keep working unchanged.

Everything is built at boot, and changing room only shows and hides objects. The `ui-theme` cap of six actions applies per page. The 36 px circle stays.

| Page | Buttons (left to right) | Touch width each |
|---|---|---|
| Kitchen | meal (FEED), drink, snack | 106 px |
| Bathroom | bath (CLEAN, enters Bath mode), medicine | 160 px |
| Bedroom | bedtime (enters Bedtime mode), BOOK (tap reads, hold opens the picker) | 160 px |
| Games corner | catch, memory, quick play | 106 px |
| Grove | the four star targets (D10), animals | 56 px each star, 96 px animals |
| Grove, away | call-home, animals | 160 px |

The Grove switches between its two pages as the pet leaves and comes home. Stars are hidden while it is away, since no care can happen then.

**"Not now" look.** Some buttons don't apply in the current state: bedtime outside the night window, medicine while the pet is well. These are shown, not hidden, so the layout stays stable. They have their own look, distinct from need-pacing's rest:
- Need-pacing's rest is grey with a filling ring, meaning "ready again soon".
- "Not now" is pale: the circle and icon colours are mixed about 60% toward the bar background, with no ring. This is done by recolouring, not opacity (§6 rule 12).
- A press on a "not now" button wiggles it (`nudge`). The pet's speech bubble shows why: a sun for "not bedtime yet", a heart for "I feel fine".

`actionbar::setAvailable(id, bool)` drives this look.

**Icons.** Most pictures exist in `img/ui`. Three new 20 px icons are drawn with `bun run icons:draw` and compiled with `bun run icons`:
- catch, a basket with falling food;
- memory, two cards;
- sun, for the "not bedtime yet" bubble.

The play menu's old tiles reused the treat and book icons, which would clash with the snack and BOOK buttons. The animals button shows the active animal's face, from the same `rig/face_icon` the picker tiles use. "I feel fine" uses the existing heart.

Quick play's rotation no longer includes the kick, which moves to the grove's ball (D11).

`play-and-games`' play-menu panel is no longer opened from the room UI; the Games corner page replaces it.

### D4. Indoor rooms are one culled draw callback each
Each indoor tile has one full-tile custom-draw backdrop. Its callback draws, in order:
1. the wall, in the theme's day or night colour;
2. the floor, below the pet's feet line;
3. the window: `SKY_COLOR` plus a small sun or moon, depending on the phase;
4. two to four furniture shapes:
   - Bedroom: a bed whose headboard sits behind the pet, a rug and a shelf;
   - Bathroom: wall tiles, a tub and a cabinet;
   - Kitchen: a table with a fruit bowl, a fridge and floor tiles;
   - Games corner: a toy box, a ball, a block and a rug.

Every primitive is culled against `layer->_clip_area`. Furniture stays clear of the pet's area and of the arrow tabs, except low pieces drawn behind the pet.

`setSkyPhase` already invalidates the scene, and it now also invalidates the indoor backdrops so the window follows the phase.

Bedtime's lamp and blanket are used in the Bedroom. The bed is drawn so the pet stands in front of the headboard, and the blanket then covers the pet's body. Bedtime mode is only entered from the Bedroom bar, so the view is already there.

### D4b. Games played from the Games corner use the grove's sky
When a full-screen game starts from the Games corner, the view switches to the Grove tile instantly, with `LV_ANIM_OFF` and before the game's first frame. This is because `play-and-games`' catch backdrop is the active biome's sky/ground layer, with the moving scenery hidden. When the game ends, the view switches back to the Games corner the same way. Memory hides the whole scene, so the tile under it doesn't matter.

### D4c. Texts through `tr()`
Every room name and grove message is a `ui-text` id with NL and EN text. On arrival, the room name shows for about 1.2 s in the top bar's badge pill.

The badge also shows "school". Navigation rests at school, so the two never compete, and the room name never replaces the school badge.

| | NL | EN |
|---|---|---|
| Room names | Slaapkamer, Badkamer, Tuin, Keuken, Spelhoek | Bedroom, Bathroom, Grove, Kitchen, Games corner |
| Reveal banner | "Je tuin groeit!" | "Your grove grew!" |
| Flowers | "Bloemen" | "Flowers" |
| Pond | "Een vijver!" | "A pond!" |
| Swing | "Een schommel!" | "A swing!" |
| Treehouse | "Een boomhut!" | "A treehouse!" |

### D5. Poop is per room, in each room's own layer
Each tile gets its own four poop objects. On the Grove tile these are the existing `s_poop`, which keep their place between the critters and the grass. `ui::setPoops(n)` shows the same count in every tile.

That is 16 extra small objects, cheap. Poop slides with its room, which reads naturally as "the mess is here too".

### D6. Scenery, decor and ambient particles run only when the grove is visible
`ui::animateScenery()` returns early unless the Grove tile intersects the screen: it is the current tile, or the tileview is animating to or from it. The same applies to the season's ambient drift:
- `fx::setAmbient` is turned off on leaving the Grove and restored on return.
- The decor layer is a child of the Grove tile, so it is never drawn indoors.

This saves indoor frame time, and it means it doesn't snow in the kitchen. The 5 fps dim mode of `power-saving` is unchanged.

### D7. Shortcuts move to the room that helps
Each shortcut performs no care action and does nothing while `navAllowed()` is false.

**The wish bubble.**
- It becomes a clickable object on the overlay, above the pet hit object.
- A tap moves to the room that grants the wish:
  - food or drink → Kitchen;
  - ball → Games corner;
  - soap or medicine → Bathroom.
- Daydream bubbles are not tappable.
- The bubble's placement rule gains one bound: it stays clear of the arrow tabs (x < 32 and x > 288 in the tab band).

**Heart meters.**
- Each `hud` meter slot becomes clickable, with a hit area of its 46 px slot × y 0–33. That is below the bar's visible 26 px, and still above every pet pose box, which starts at y ≥ 38.
- Tummy and drink → Kitchen, fun → Games corner, clean → Bathroom.
- The name, the age line and the badge stay non-clickable.

**Grove stars.** Tapping a star moves to the room that earns it: tummy → Kitchen, fun → Games corner, clean → Bathroom, bedtime → Bedroom.

These shortcuts are what keep care short:
- For an asking pet, the bubble and then the button are two taps from anywhere.
- For a need the child notices on the meters, it is the same two taps.

### D8. Where the view goes on its own
These moves are instant (`LV_ANIM_OFF`), before the next visible frame:
- **Egg, away or school starts** → Grove.
- **The screen lights from dark** (a tap, BOOT or the schedule) → Grove for an egg or a pet that is away or at school; otherwise Bedroom during the night window, Grove outside it.
  - The bedtime cue at bedtime therefore opens the Bedroom with the bedtime button ready.
  - The morning wake opens the Grove.
- **A game ends** → the room it started from (D4b).

Nothing else moves the view. After a tuck-in the child stays in the Bedroom until they leave it.

### D9. Grove unlocks: four custom-draw objects with an optional per-biome layout
The Grove tile gets four unlock objects. Each one's draw function reads the active biome's layout:
- **treehouse:** its own trunk, a ladder and a hut, left back, over about x 4–80 and y 36 to the horizon;
- **swing:** an A-frame on the right, about x 244–312;
- **pond:** a flat ellipse just below the horizon on the right, filled with `SKY_COLOR` so it reflects the sky, with a lighter rim;
- **flowers:** one object, up to 8 small flowers in the front strip, at fixed x slots off the pet's area and the poop columns.

The treehouse, swing and pond are inserted after the trees layer and before the clouds. The flowers go after the grass. That gives the "unlock layering" spec without moving any existing object.

`Biome` gains `const GroveLayout* grove;` (null means the defaults). The layout holds:
- the anchor positions, including the ball's rest spot;
- the flower x slots;
- `GroveDrawFn draw[4]`, overrides for each unlock, null by default.

Positions are relative to `geom.horizonY`, so different horizons work. No existing biome initializer changes: the trailing field zero-initializes.

The swing, pond and treehouse objects are clickable (D11). Taps reach them because the overlay is not clickable (D1). The flowers only wiggle when tapped.

Cost: four objects, no pictures, a few hundred bytes of code-side data.

### D10. Grove stars: four picture targets in the bar
The Grove page's star widget is four 56 × 44 px targets. Each is drawn as a star with its need's 14 px picture: bowl, ball, soap, moon.
- **Earned:** a gold star with a full-colour picture.
- **Not yet:** a cream star with a grey outline and a faded picture.
- **The third star** carries a small flower mark in its corner. It shows, without words, that three stars grow a flower.

The four targets are one custom-draw object with a manual hit-test on x, so the bar doesn't need four extra LVGL objects. It redraws only when the stars change.

**Star pop at the moment of care.** When a star is earned for the first time today, it shows in whatever room the care happened:
- a star particle pops from the pet (`fx`, the same pool as the care sparkles);
- if the Grove is shown, the star's slot in the bar also sparkles.

### D11. Grove play
**The ball in the grass.**
- An animal with `CAP_KICK` shows its kick-ball prop, scaled down, resting at the layout's ball spot in the Grove's front strip. It is one `lv_image` on the Grove tile.
- A tap runs the existing kick play (`PLAY_KICK`), which counts as a play. While the kick runs, the resting ball hides and the kick ball takes over.
- Animals without a kick ball show no ball.

**Visits.** A tap on the pond, swing or treehouse while the pet is awake, well, home and idle starts a visit of about 3 s:
1. The pet hops in whole-pixel steps toward the unlock's anchor. Its x is clamped so the pet stays fully on screen.
2. It plays a short rig motion:
   - **swing:** sways with the swing;
   - **pond:** crouches, with a splash of droplet particles;
   - **treehouse:** looks up and waves, with an ear and tail flick.
3. It hops back.

The motion uses the same pose-series mechanism as tricks: whole-pet whole-pixel steps, head steps and existing parts, with no new art. It runs through `pet_view` with priority kick > visit > tic > emotion.

A visit counts as a quick play: Fun, weight burn and the fun star. It gives no play point. When the pet can't visit (asleep, sick, eating, busy), the unlock only does its small reaction: the swing sways, the pond ripples.

**Show-off tricks.** In the Grove, a happy, awake, idle, home pet that knows at least one trick performs one at random now and then, about every 45–90 s.
- They don't happen while a wish or speech bubble is showing, after the doze has begun, or indoors.
- They give nothing: no need change, play point or star.
- Tapping the pet still performs a trick, in every room, as today.

### D12. Grove rules are pure core; a grove day runs wake to wake
`src/core/grove.{h,cpp}` is hardware-free, added to `[env:native]` `build_src_filter`.

```c
enum Star : uint8_t { STAR_TUMMY = 1, STAR_FUN = 2, STAR_CLEAN = 4, STAR_BED = 8 };
struct GroveState { uint16_t goodDays, starsDay, lastCredited; uint8_t stars, pendingReveal; };

bool     score(GroveState&, uint16_t today);            // credits starsDay once if starsDay < today, >= 3 stars, > lastCredited
bool     earn(GroveState&, Star, uint16_t today);       // score() first, then reset stars if today > starsDay, then OR the star; true if it was new today
uint8_t  level(uint16_t goodDays);                      // 0..4 at 1/3/5/8
uint8_t  flowers(uint16_t goodDays);                    // min(goodDays, 8)
uint16_t groveDay(int64_t localMinutes, int wakeMin);   // calendar day of (local time - wake time)
```

**The grove day.** It is the calendar day of `local time − wake time`, using the care rules' wake time (default 07:00, or the setup value). An evening, the night after it and the hours before wake time all belong to one day. So a tuck-in at 00:20 or a meal at 06:50 needs no special case.

**When a day is scored:**
- `earn` always scores the old day before it clears the stars, so no star is lost to the reset.
- `score` also runs at the wake transition, at boot and on species activation.
- `lastCredited` guarantees each day is credited at most once, whatever the number of reboots or activations.
- Nothing ever decrements `goodDays`.

**Without a clock** (no network time, the care rules' clock-unknown state), the day is `poweredOnMin / 1440`. `poweredOnMin` is one global counter in the grove record. It is advanced once a minute from the loop clock, which keeps running through `power-saving`'s light sleep. It is saved with the record at most every 15 minutes and before sleep, so a power cut loses at most 15 minutes.

`hatch-and-grow`'s own no-clock counter is per animal and only starts when that animal hatches. So the grove keeps its own counter and does not borrow it. Nothing depends on the two agreeing.

**Which events earn stars.** The hooks in `main.cpp` sit where the care actions already fire:
- `meal()` → tummy;
- a counted game, quick play, kick, grove visit or cuddle session → fun;
- bath completion (`clean()`) → clean;
- `tuckIn()` → bedtime.

Only the active animal's `GroveState` changes.

### D13. Grove record in its own NVS key; reveal at the first touch
`src/io/grove_save.{h,cpp}` stores `{ver; uint32_t poweredOnMin; GroveState sp[8];}` (about 90 B) under the `grove` key. This follows the pattern of the `play` and `life` keys.
- An absent key means defaults. A known older version is upgraded field by field, and an unknown one starts fresh.
- It is written when a star is earned, when a day is scored, when a reveal has played, and in `power-saving`'s save-before-sleep step.

**Reveal.** When `pendingReveal` is set, the reveal waits for the child's touch. A tap that wakes a dark screen counts: it still presses nothing (`power-saving`), but the banner greets the child who is there. A schedule wake that nobody touches shows nothing. The pet must be awake, home and in Normal mode. Then:
1. `candy-redesign`'s banner shows "Je tuin groeit!" with the new unlock's name.
2. If the Grove is current, a burst plays at the newest unlock's rectangle; otherwise the burst waits for the next time the Grove is shown.
3. The flag clears and is saved.

## Risks / Trade-offs

- **The room slide may be too slow.** Animating a tile change redraws the whole tileview area each frame, and the grove is the costliest scene (35 ms or more per frame).
  → Story 1 enables the tileview and logs the frame times of a Grove→Kitchen slide over serial. The animation stays only if every frame is under about 45 ms and the slide finishes within 400 ms. Otherwise `rooms::go` uses `LV_ANIM_OFF` (instant switch). The spec allows either.
- **Taps falling through the overlay.** The grove's unlocks and ball rely on LVGL's hit search passing over a non-clickable overlay to the tile below.
  → Story 1 verifies this with a tap on a grove object. The fallback is a full-screen world-input object that forwards taps by hit-testing the unlock rectangles, the old D2 design.
- **The 72 KB pose buffer and the rig parts compete with LVGL objects for heap.**
  → Everything is created once at boot: about 50 objects (5 backdrops, 16 poop, 4 unlocks, the ball, the star widget, the button pages, tabs and dots). This is measured with `logHeap` in story 1. There is no per-change allocation, and the biggest single allocation is unchanged.
- **Visits add a third whole-pet motion beside kick and catch.**
  → They use the trick pose mechanism and `pet_view`'s priority order. They come late (story 8), so the rest of the change stands without them.
- **Two taps where today there is one.** Care now takes a room move plus a button, where the global bar took one tap.
  → The shortcuts keep every asked-for need at two taps from anywhere, the screen wakes into the room that fits, and the room is the child's own choice. The child liked per-room actions in the mockup. The trade was accepted on 2026-12-05 after an adversarial review.
- **`touch-controls` "Action buttons", `care-rules` and `mini-games` requirements are rewritten here.**
  → Each MODIFIED block is copied from `openspec/specs/` just before archiving, in case another change edits them first.
- **A day with no wake transition (device off overnight)** must still close.
  → Scoring also runs at boot and inside `earn`, against the current grove day.

## Migration Plan

- The first boot finds no `grove` key, so every animal starts at 0 good-care days with no stars. The grove looks exactly as before, apart from the ball in the grass.
- Rooms need no saved state, because boot opens in the Grove.
- **Rollback:** an older firmware ignores the `grove` key. Biome data is unchanged except for the zero-initialized optional field.

## Open Questions

- **Exact unlock positions, flower slots and the ball spot per horizon.** These are tuned on the device in task 7.3, with no spec change. A biome whose props clash gets a `GroveLayout`.
- **Should a counted book earn the fun star?** Not for now: books already teach tricks. Revisit after play-testing.
- **The 36 px circles.** Room pages have room for bigger circles: the mockup's button-size tweak tries 44 and 52 px. They stay 36 px (`ui-theme`) unless the device test says otherwise.
