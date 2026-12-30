# Architecture — ImagiBuddy

_Updated 2026-12-05 — as-built after the swappable-animals refactor, the LVGL migration and the glow-up run (kind care rules, setup mode, the parts rig for all six animals, the candy UI, hatch-and-grow, play-and-games, need-pacing)._

The giraffe is no longer hardcoded: it's **one data descriptor in a registry**, and animals
are switched on-device. Render and animation read the *active* descriptor, so a new animal is
data, not a code fork. The authoritative invariants are the architecture spine
(`openspec/changes/archive/2026-07-01-swappable-animals/design.md`, AD-1..15); this doc
is the as-built summary.

## 1. Layers (one-way dependencies)

```
main  →  { render, anim, rig, species, core }  →  hardware libs
              anim/pet_view → rig                      (rig → LVGL only)
```

| Layer | Files | Role |
|---|---|---|
| **core** | `pet.{h,cpp}`, `core/{sky,moon,forecast,place,holidays,care,life,herd,play,season,setup_rules,text,battery,version,tap}.{h,cpp}`, `core/{meter,rest,font_range}.h` | Pure logic, no hardware. `pet` (left at `src/pet.*`) = meters, emotions and the kind care rules (sick, away, weight, bedtime, grumpy). `sky` = solar/phase math. `moon` = the moon's shape from the date. `forecast` = the CSV parser and what the grove shows at an hour. `place` = the checks on a home town. `holidays` = found and typed school holidays, the holiday CSV and the checks on a region. `care` = schedule + boot catch-up. `life` = stages, egg warmth, naming, gifts. `herd` = one live `Pet` per off-screen hatched animal, the picker badge and the animals-button marker rule (§12). `play` = touch metering, tricks, best score. `season` = decor dates. `setup_rules` = the settings POD + validation. `text` = the NL/EN table (`tr()`). `tap` = when a lifted finger counts as a tap, and the 3 s hold. `version` = the firmware's own number (`FW_VERSION`) and the rule for a newer one. `meter` = a care value as a bar length and colour level; `rest` = the FEED/DRINK button cooldown timer. All compile + unit-test under `env:native`. |
| **species** | `species/species.h`, `species/registry.{h,cpp}`, `species/<animal>.cpp` | The `Species`/`AnimSpec`/`Biome`/`FoodItem` **data types** + the registry + each animal as a data file. Hardware-free (a `struct DrawCtx` forward-decl only, for the biome tree-hook pointer). |
| **anim** | `anim/engine.{h,cpp}`, `anim/pet_view.{h,cpp}` | Species-agnostic animation engine: the emotion-base pose floor, idle rotation/tics, the foreground effect pool (eat/sleep Z's/thought bubble/bubbles/butterfly), per-species food (a const image in flash). Reads the active descriptor; shows/hides/moves pooled LVGL objects; never touches the panel. **`pet_view`** is the one seam every pet write goes through: it attaches the active species' part set to the pet rig and owns the parts arena. |
| **rig** | `rig/part_set.h`, `rig/pet_rig.{h,cpp}`, `rig/face_icon.{h,cpp}`, generated `art/<species>_{parts,props}.{c,h}` | The pet rig: every animal is drawn from separate parts (body, head, eyes, mouths, extras, appendages) as one transparent container + slot `lv_image`s created once; breathing, blink, eye-follow, mouth-on-touch, proportions. LVGL + libc only (no Arduino), so the Mac simulator (`tools/sim/`) builds the same files. The generated art is const flash data; the RAM-tier parts are copied into the **parts arena** (one 72,000 B block). `face_icon` builds the picker tile from a part set. |
| **render** | `ui.{h,cpp}`, `render/{display,draw}.{h,cpp}`, `include/lv_conf.h` | **LVGL 9.6 is the only renderer.** `ui` builds the scene object tree (biome sky/ground/stars/trees/grass layers, sun/moon, clouds, birds, critters, poop) + the meters/buttons, and holds the procedural art; sole writer of `SKY_COLOR`/`GROUND_COLOR` + the sky-phase id. `render/display` = LVGL display over TFT_eSPI (the only code that writes pixels to the panel). `render/draw` = `DrawCtx` + clip-culling primitives + `obj`/`show` helpers. |
| **ui** | `ui/*` (`theme`, `hud`, `actionbar`, `fx`, `decor`, `egg`, `namepad`, `taps`, `question`, `gift`, `pethit`, `bath`, `bedtime`, `rooms`, `interiors`, `gameshell`, `catchgame`, `memorygame`, `pickerbadge`, `pickerbattery`, `icons`, `fonts/`) | The candy chrome and the screens built on it. LVGL only (the simulator builds the same files); objects created once, no runtime allocation. See §10–§13. |
| **play** | `play/tricks.{h,cpp}`, `play/tuning.h` | Trick keyframes (seven: flip, dance, wink, bow, peekaboo, wiggle, big jump) played as a rig overlay through `pet_view`, and every play/books tuning number. Pure data. |
| **setup** | `setup/{setup_mode,portal,grownups,sky_cities}.{h,cpp}`, `setup/portal.html` | Setup mode: the bilingual page, on the pet's own network and then on the home Wi-Fi; a separate boot path. |
| **io** | `io/{save,play_save,settings,https_get,weather,holidays,update_check}.{h,cpp}` | NVS persistence (§5): care + active species, life, play, grown-up settings. `https_get` = one small HTTPS request; `weather`, `holidays` and `update_check` = the nightly requests and what they remember (§3 "Power"). |
| **orchestration** | `main.cpp` | `setup`/`loop`, timing, LVGL touch indev, WiFi/NTP driver, the **active-species pointer + atomic swap**, backlight, the picker UI. |

## 2. The species descriptor (single source of animal truth — AD-11)

`Species` (in `species.h`) carries **everything** animal-specific, so no giraffe-ism leaks into
render/anim/main:

- `name` (internal id / `img/` folder / save key), `displayName` (picker label).
- `geom` — `w,h,x,y` + `horizonY` (buffers are sized from this; nothing assumes 150×160).
- `anchors` — mouth / food-drop / sleep-Z / thought-bubble (`dreamCx/Cy`: wishes and daydreams) positions.
- `caps` — `Capability` flags (CAP_KITE/CAP_KICK): opt-in signature moves.
- `anims` — `AnimSet` (idle rotation + variable-length tics).
- `biome` — `Biome` (8-phase palette table + grass/stars/trees/fireflies + a tree draw-hook; trailing, so a biome
  may leave them out: `grove`, its own grove layout (null = the default), and `visitors`, the day's visitors this world
  gets (a `today::Scene` bitmask, 0 = all six, at least four; fresh-days-and-wardrobe D4)).
- `food` — its own `FoodItem` (a const image compiled in by the cut tool + size); `img == nullptr` draws nothing.
- `snack` — its own treat (`FoodItem`, 32 px), never the meal: SNACK drops it, FEED drops `food`.
- `ball`, `dreams`/`dreamN` — the kick ball and daydream pictures (64×64; never a wish look-alike: no food, drink, ball, soap or medicine), const images from `src/art/<species>_props.h`.
- `parts` — the generated `PartSet` the rig draws (required). The picker tile is its head, so there is no icon field.

The registry (`registry.cpp`) holds the `SPECIES[]` list; `main` is the only module that swaps
(`setActiveSpecies`), everyone else reads `activeSpecies()`.

## 3. Runtime shape (single-threaded `loop()`, ~5 ms `delay` + LVGL)

```
loop():
  powerDarkPoint()            (power-saving: enter dark / light-sleep until a wake / leave dark; before `now`)
  apply latched species swap  (top of loop only — AD-13; lv_refr_now first so "swapping..." shows)
  pet.update(dt)              (world-clock rules; skipped while an egg screen or a game is up)
  updateDayNight() [1/min]    (recompute sun pos + phase; setSkyPhase indexes the ACTIVE biome)
  name hold -> renaming       (`renameTick`: `tap::HoldTracker` on the raw touch; the tap/press events come from LVGL buttons)
  picker modal (if open): lv_timer_handler() + return (scene hidden, frozen)
  ui::animateScenery()        (move pooled movers / sway grass; LVGL redraws only what changed; does nothing unless the Grove is shown)
  anim engine: resolve the one pet writer this frame (kick > visit > tic > emotion — AD-5)
  anim::show*()               (position/show/hide the pooled foreground effects)
  meters / poop / rest rings update on change · save::tick(now) (throttled ≤ once / 5 s)
  lv_timer_handler()          (indev read -> button events, then render what's invalid)
```

**The scene is an LVGL object tree**, created once at boot and only moved / shown / hidden /
invalidated afterwards (`draw::obj`, `draw::show`). Back to front:

```
screen
├─ scene root (ui::sceneRoot — the whole world, hidden while the picker / keypad / memory board is up)
│   ├─ tileview (ui::tileview — 5 room tiles; not draggable, scrolled only by rooms::go; grove-and-rooms D1)
│   │   ├─ Bedroom, Bathroom tiles   backdrop (ui/interiors, custom draw, at the back) + 4 poop objects
│   │   ├─ Grove tile (ui::groveTile)
│   │   │   ├─ sky layer      custom draw: sky / ground split at horizonY, stars
│   │   │   ├─ celestial      the sun (moved along its arc) or the moon (one fixed place, core/moon's shape)
│   │   │   ├─ trees layer    custom draw: biome tree hook per TreePos
│   │   │   ├─ decor layer + props (seasons, birthday)
│   │   │   ├─ clouds ×2, birds ×3, fireflies ×12, wandering butterfly, the day's visitor, poops ×4   (pooled movers; every indoor tile has its own 4 poops)
│   │   │   └─ grass layer    custom draw: swaying blades (behind the pet, so they show around its legs)
│   │   └─ Kitchen, Games corner tiles   backdrop + 4 poop objects, as above
│   └─ overlay (ui::overlay — plain, not clickable: presses fall through to the tile; nothing on it slides)
│       ├─ pet rig        container + slot lv_images (the active species' parts)
│       ├─ worn gift, foreground pool  food / snack image, glass (ui/drink), sleep Z's, thought cloud+image (wish or daydream), play butterfly, bubbles
│       ├─ ball (rotating lv_image), kite, the visitor's front twin (§12b), fx particles + speech bubble
│       ├─ pet hit object, wish touch target (above it), bath sponge + bar + bubbles, bedtime blanket + lamp
│       └─ room tabs ×2 (32×56 px, y 86-142) and dots ×5 (y 30)   (ui/rooms)
├─ controls: top bar (`hud`: 4 meters, each a 12 px icon + a track and a fill `lv_obj`; four transparent touch areas above it), action bar (six hit containers, each a 36 px circle; FEED and DRINK also hold a hidden rest `lv_arc`), the Grove page's star widget (`ui/stars`, one custom-draw object, §12b)
└─ lv_layer_top: the animal picker (built on open, deleted on close)
```

- **Custom-draw layers** (sky, trees, grass, and each small procedural mover) draw in
  `LV_EVENT_DRAW_MAIN` through `DrawCtx` + the `draw::` primitives. LVGL calls them once per
  invalidated area per 24-row chunk, so every primitive **culls against the clip area**
  (spike: 185 ms → 45 ms busy frame). No hand-compositing: LVGL clips, blends and orders.
- **Rooms** (grove-and-rooms D1): `rooms::go(i, anim)` (`src/ui/rooms.*`) is the only way the tileview moves,
  and it switches instantly. A measured slide redrew the whole screen every frame at 140-158 ms a frame
  (3-4 frames, 470-540 ms in all), far over the 45 ms / 400 ms limit; an instant switch is one such frame.
  Grove layers draw at absolute screen x, which is right only because the Grove tile is either at x 0 or off
  screen: a future slide would need the tile's offset in those callbacks (the indoor backdrops already draw
  relative to their own origin).
  **Indoor rooms** (D4, D5, D6): each indoor tile is one full-tile custom-draw backdrop (`ui/interiors`: rects, circles
  and ovals, no pictures) with its own four poop objects above it (`ui::POOP_X/Y`, created in `buildScene`; the
  backdrop is moved to index 0; `ui::setPoops` shows the same count in every tile). It draws wall, floor and a
  window with the live `SKY_COLOR` and a sun, or a moon and stars while the theme is in night, then the furniture;
  night colours are the day ones mixed toward `theme::NAVY`, so `setSkyPhase`'s repaint is all a phase change needs.
  The floor line is y 147 (the top of the poop boxes); `static_assert`s keep every piece off the tabs, the bars and
  the poop boxes, and only low pieces (bed headboard, tub, rugs) overlap the pet's box. **Scenery moves only when
  seen**: `ui::roomChanged` (from main's `onRoomChange`) keeps a Grove-shown flag inside `ui.cpp` (which must not
  link `rooms.cpp`: the desktop sim builds it). Off, `animateScenery()` returns at once and `fx::pauseAmbient`
  removes the season's drift (it lives on the overlay); on, the sway is re-latched, the movers are placed (positions
  come from the absolute loop clock, so nothing piles up while away) and the drift restarts. Logs
  `[rooms] scenery paused|running`.
  **When navigation rests** (D2): `navAllowed()` in `main.cpp` is the one predicate (Normal mode, not an egg,
  at home; a tucked-in sleeper keeps it). `roomsSync()` runs once a pass after the care tick and flag refresh,
  above every early return, and after every `setMode`; it pushes the predicate to `rooms::setNavVisible` (tabs
  and dots hidden) only on a change, and pins the view to the Grove for an egg, school or grandma's.
  **Automatic moves** (D8) are instant, log `[rooms] auto -> N (why)` and never show the room name: that pin;
  a game ending, back to the room it started from; a lit wake from Dark (see Power).
  **Shortcuts** (D7): a tap on a wish bubble or a heart meter moves to the room that helps, through one
  `shortcutTo(room, kind, what)` in `main.cpp`: nothing while `navAllowed()` is false, nothing when already in that
  room, no care action, and the room's name in the badge like a tab tap (`rooms::goByChoice`). Logs
  `[rooms] shortcut wish|meter <what> -> N`. The wish is `anim::buildThoughtTap`'s transparent object, built right
  after the pet hit object on the overlay (so above it), placed by `showThought` over the cloud's body and shown
  only for a wish: a daydream, a speech bubble or a hidden cloud has no target, so that press falls through (to the
  pet's own tap, as before). It ignores a press while a cuddle session is open (a rub that lifted and pressed
  again over the cloud stays a cuddle). The meters are four transparent `hud` touch areas, direct screen children
  above the bar (LVGL looks into a parent's children only inside the parent, and the bar ends at y 25): y 0-33 and
  gapless from x 109 to the edge, tummy and drink to the Kitchen, fun to the Games corner, clean to the Bathroom;
  the name, age and badge take no touches, and `hud::setVisible` hides the areas with the bar. A tab press still
  wins over a wish (the tabs are above it), and the bubbles keep clear of the tabs (below).
- **Pooled movers/effects**: a fixed pool created at boot; "animating" = `lv_obj_set_pos` or a
  hidden-flag toggle (LVGL invalidates old + new areas). Foreground objects are created after the
  pet, so they cross the pet's area with no split code.
- **The thought bubble** (books-tricks-wishes D8): one 112×92 custom-draw cloud + one `lv_image`.
  `anim::showThought(show, img, tappable)` takes any const image and centres it on the cloud from the image's
  own size (40 px wishes and food, 64 px daydreams), no scaling; the pet glances at it. The cloud sits up-right
  of the head but stays clear of the arrow tabs (grove-and-rooms D7): when its right side would pass x 236 it
  flips to the head's left with its connector dots mirrored (and stays flipped until the right side has 12 px
  to spare), and the centre is clamped to x 87-236 on the head's right, 84-233 on its left. `tappable` (a wish) also shows its touch target. `main.cpp`'s
  `bubbleTick` picks the picture: a wish (`Pet::wish()`, below 40: the species' food or the 40 px
  `icon_wish_glass/ball/soap/medicine`; 3.8 s on, 12 s gap) else, while Happy, the next daydream
  (`Species::dreams`, 20 s gap). It pauses (and hides at once) for an egg, sleep, away, eating, play,
  clean, a trick, Reading, a party, any `Mode` but Normal or the picker / keypad, and hides when the
  wish changes. Today's idea (fresh-days-and-wardrobe D5) takes the daydream's turn with the 16 px idea mark in the
  cloud's corner (`showThought`'s `mark`). Once a day the **morning dream** (D6) comes before all of these: a RAM
  latch (`dreamTouchTick`: the animal and grove day of a touch, the waking tap too, with the pet awake and home; it
  forces `todayLook` when the day has not rolled over yet) arms it (`morningDreamArmed`: `today::dreamOwed`, the open
  day fixed and `FLAG_TOLD` clear, and not life day 1). While armed no other bubble starts; it shows once
  `morningDreamClear` (nothing ahead of it pending or playing: a growing-up party, `milestoneDue`, the grove's
  `pendingReveal`, `decor::greetingPending`, `fx::bannerBusy`, the idea's joy), so it follows them without another
  touch and a wish waits behind it (also while a party or a milestone waits for its touch). A bubble already showing
  at the touch finishes first. Its picture
  is `today::dreamFor` (the idea's picture, the visitor's 26-32 px icon, else the next daydream) with the "z" dream
  mark, 5 s, any mood, 1 s after the bubble before it hid; only a pause hides it early (it comes back), and its
  natural end saves `FLAG_TOLD`. The worn gift is built before the pool, so it draws behind the cloud.
- **Art** is const **RGB565A8** `lv_image_dsc_t`s in flash (colour plane then alpha plane, 3 B/px),
  generated by `tools/cut_parts.py`; nothing is decoded at runtime. The only RAM image is the 80×80
  kick ball (it rotates every frame): `reloadBall()` copies the active animal's ball into it, then
  `lv_image_cache_drop` + re-sets the src.
- **Display**: one 320×24 partial draw buffer (15 KB), blocking SPI flush via TFT_eSPI
  (`setSwapBytes(true)`: LVGL renders little-endian RGB565 and the generated art is LVGL-native; any other
  combination gives scrambled colours), millis() tick, `LV_DEF_REFR_PERIOD` 33 ms.
- **Touch**: an LVGL pointer indev over the XPT2046 — raw pressed/released (no debounce, so
  taps and rubs see exact press edges), read timer 10 ms, wake-on-tap inside the read
  callback so the tap still reaches the widget. The home screen (care actions, room
  tabs, the pet, the egg) and the games act on `LV_EVENT_PRESSED`. **Every screen on top of it acts on lift**
  (safer-choices): its buttons are wired with `taps::onTap` (`ui/taps`), which counts a tap when the finger came down
  on the button and lifted on it (`tap::ReleaseJudge`: 8 px margin, one wild sample skipped), so sliding off cancels,
  and the button stops looking pressed while the finger is off it. `LV_EVENT_CLICKED` won't do: it fires after a
  slide-off too. `holdTouch()` in `main.cpp`, called wherever such a screen opens, closes or changes to its question,
  hides the finger from LVGL and from the raw readers until it has really lifted (100 ms without contact), so one
  touch never acts on two screens. Starting a game doesn't call it (catch steers with that finger).
  The 3 s holds (the pet's name, the picker's gear) are trackers in `loop()` with a 160 ms dropout grace
  (`tap::HOLD_GRACE_MS`; resistive touch drops out mid-hold), not `LV_EVENT_LONG_PRESSED`.
- **Boot order**: GPIO21 (backlight) driven low and the RGB LED off as the first statements, the parts
  arena allocated first (largest block), then WiFi/NTP (`syncTime`, driver needs the heap; a lit boot waits
  at most 8 s for Wi-Fi + 4 s for NTP, a quiet boot 10 + 8; the nightly check adds the weather, holiday and version requests, 35 s together), then LVGL init + object tree, then the first
  frame (`lv_refr_now`) and only then the backlight. There is no `TFT_BACKLIGHT_ON`: TFT_eSPI never touches
  GPIO21.
- **Power (power-saving)**: `core/power` (`power::Idle`, pure) decides Awake → Dozing → Dimmed → Dark;
  `main` applies it. Doze = no look (the pet keeps its real mood; the sleeping look is real sleep only); Dim = backlight 28 + LVGL refresh 200 ms + loop delay
  20 ms; Dark is applied at one point, `powerDarkPoint()` at the top of `loop()`:
  - **light sleep only** (`esp_light_sleep_start`; power-saving D5): the pet never deep-sleeps. RAM, LVGL, the rig and
    the arena stay. Setup mode is the one exception (the **Setup mode deep sleep** bullet below);
  - **enter**: save, `Serial.flush`, backlight 0 (LEDC duty 0 — no PWM duty during sleep), panel sleep through
    `render/display` only (`display::sleep`: waits for a flush, DISPOFF + SLPIN);
  - **wake sources**: GPIO36 (PENIRQ) and GPIO0 (BOOT), armed with the touch ISR disabled first
    (`gpio_intr_disable`), restored after (NEGEDGE + `gpio_intr_enable`); the touch is confirmed with
    `ts.isrWake = true; ts.touched()` (the waking edge is lost), BOOT with `digitalRead(0)`; a rejected sleep
    (a pin already low) is a GPIO wake; unconfirmed wakes are silent (dark again, counted). A `DarkWake::Boot` wake
    calls `grownups::markWakePress()` right after `darkSleep()` returns, before the battery read and the empty early
    return (setup-deep-sleep D5), so the waking press's release does not sleep again, the press that asked for the
    charge-me screen included (its 3 s and 10 s holds still work; the `5` debug key's BOOT-as-tap is marked too);
  - **after any wake** one loop pass runs with the panel asleep and nothing rendered, so the normal care tick
    charges the gap first; a lit wake then **picks the room** (`wakeRoom`: the Grove for an egg / away / school,
    else the Bedroom in the night window, else the Grove; grove-and-rooms D8) and **refreshes before the
    backlight** (`lv_refr_now`, DISPON, backlight), so the screen lights on the right room;
  - **the waking tap is swallowed**: `touchRead` reports RELEASED until a ≥ 100 ms raw release (only wakes from
    Dark; Dozing/Dimmed taps act);
  - **care across dark (D7)**: the timer wakes the device 1 s after the earliest world-clock change
    (`care::nextEdgeUtc`: bedtime, wake time, each school day's own start/end; or main's offline nap / stage nap start and
    end), so the flags never change inside a sleep. The wake pass charges the gap (`chargeCare`, ≤ 60 s steps
    of the normal `Pet::update`; no catch-up cap or floor), **then** refreshes the flags (`refreshCareFlags`,
    throttle bypassed). A flag flip there is the edge: wake time, bedtime (untucked) and school end light the
    screen (`lightForEdge`: `litWake` + SLPOUT, relit at the next loop top); everything else saves when dirty
    and sleeps again. Dark minutes count as powered-on life minutes; a baby's nap counter runs in the dark.
    The armed reason is a `DarkTimer` (`Edge`, `OfflineNap`, `NapStart`, `NapEnd`, `TimeCheck`, `ClockRetry`,
    `Blink`, `BatteryCheck`, and the developer's `Test`), logged `[power] timer Ns (<name>)` when it changes; `None` (no timer,
    touch and BOOT only) logs `[power] timer none (touch / BOOT only)`;
  - **the battery on every dark wake** (battery-awareness D2): `readBattery()` runs right after `darkSleep()`
    returns, before anything is lit (a resting finger's unconfirmed laps at most once a second);
  - **the red blink is the only light allowed while dark** (battery-awareness D5), and only when built with
    `BATTERY_BLINK=1`. It is off by default because the cell covers the LED in the case, and then the LED never lights and no
    `Blink` wake is armed. When built in: while the level is VeryLow or
    Empty and `battBlinkAllowed()` (outside the night window as fed to the animals, `pet.night()`, so `N`/`D`
    count; with the clock unknown, not while `pet.nightSleeping()`), IO22 goes low for `BATTERY_BLINK_ON_MS` (2 s) every
    `BATTERY_BLINK_MS` (`[battery] blink`). One tick, `battBlinkTick`, in the loop after the flags refresh: lit it
    starts the pulse and ends it on a later pass; on a silent dark wake pass it pulses with a blocking `delay`
    (the panel sleeps). `darkTimerUs()` offers `DarkTimer::Blink` at the next blink under the same predicate, so
    an overdue offer is always consumed; the Blink wake is an ordinary silent timer wake (care charged, flags
    refreshed, dark again; only an edge lights). The pads keep their level through light sleep, so the dark point
    drives IO22 high before it sleeps or restarts, a shutdown handler does on every `esp_restart()`, and a boot
    drives IO22/16/17 high first. Nothing else lights while dark: the RGB LED's other colours stay off;
  - **the dark stop** (`s_darkStop`: `DarkStop::None` / `Close` / `Dark`, with a reason `s_darkStopWhy`:
    `DarkWhy::Empty` or `Boot`) takes a lit screen to Dark at two loop tops in `powerDarkPoint`, for an empty cell
    or a short BOOT press. First `darkStopClose` cancels what is open (a game through `setMode(Normal)` with
    `s_gameNoResult`, so `gameFinish` counts nothing and the best stays, `[play] <game> closed by the empty|boot
    stop: ...`; bath, bedtime; picker and keypad through `powerCancelModals("empty"|"boot")`) and swallows the
    finger, and that pass's `lv_timer_handler` runs the panels' async deletes (a closed keypad stays pending,
    `s_nameHeld`, held while a stop is pending, so it reopens after a later lit wake); then
    `power::Idle::startDark` (as a dark boot: no edge, no dim write) and the normal dark entry (charge, refresh,
    `enterDark`, which saves). Only `Empty` sets `s_chargeMeDue`. Empty wins: an empty read sets `Close` + `Empty`
    over a pending BOOT stop, and the recovery clears only an `Empty` stop;
  - **the empty stop** (battery-awareness D6): `s_battEmpty` follows the Monitor in `readBattery()`: set at Empty,
    cleared silently at any other level, Unknown included (`[battery] empty: recovered`; the next lit wake is the
    normal `leaveDark` + `wakeRoom`). Set while lit, it starts the dark stop with `DarkWhy::Empty`
    (`[battery] empty: stop` at Close; the keypad stays pending until a lit wake after the recovery); at Dark,
    unless `pet.night()`, everything is saved and the charge-me screen shows before `enterDark`. Set on a dark wake read, it only
    sets the flag. While empty: `lightForEdge` never lights (`[battery] empty: the edge stays dark`; the edge is
    applied in the dark, so care gets its morning); `powerActivity` does nothing while Dark (a BOOT poll or a key
    cannot wake it), and `leaveDark` re-forces Dark as a safety net; a touch or BOOT wake reads a whole run
    (`RUN_READINGS`) first, so a charged cell lights normally at once, else it sets `s_chargeMeDue` and the next
    loop top shows the charge-me screen (at night too: it was asked for) and sleeps again; `darkTimerUs` offers
    `DarkTimer::BatteryCheck` `BATTERY_CHECK_MS` (5 min) after the last read, consumed by the read every dark wake
    does. **The charge-me screen** (`showChargeMe`, only from the loop top) is a cream panel on `lv_layer_top()`
    with `icon_plug_big` and `tr(ChargeMe)`, built and deleted in the call (nothing kept, like the grown-ups'
    panels). It is static, so one `lv_refr_now` draws it (scene root hidden meanwhile), then DISPON when the panel
    slept and one `[power] backlight 255`; then a blocking hold of 4 s that also lasts until the finger and BOOT
    are up (at most 10 s), so the asking press cannot wake the next sleep; then `grownups::forgetPress()` settles the
    BOOT debouncer, since `poll` never saw that release (else the next wake would read a minutes-long hold: the
    hint or erase screen in a dark pass). Nothing else runs in the hold: no
    `lv_timer_handler` (no `touchRead`, no widget event) and no care tick (the next pass charges the gap; the
    wake pass before it already did). The caller writes backlight 0 and puts the panel to sleep (`enterDark`
    when the stop was lit). An empty boot (`[battery] empty at boot`, after the boot burst) draws no first
    frame: it starts Dark like a dark boot, and a lit boot shows the charge-me screen from the first loop top;
  - **loop order is load-bearing**: `chargeCare(now)` runs before `refreshCareFlags()`, so a gap is charged under
    the flags that held for all of it. Never move a flag refresh above the care tick. Before the first dark sleep
    main charges and refreshes too (an edge in the throttle's last minute must not be slept across). Which edge woke
    the board is read from the flag flip after the wake, never from the armed timer (the light-sleep clock runs fast,
    and a 0 timer would mean "no timer");
  - **the backlight is lit in one place per path**: a lit boot at the end of `setup()` after the first frame, setup
    mode after its first frame, a dark wake in `leaveDark` after a fresh frame, and the charge-me screen in
    `showChargeMe` after its frame (the empty stop, a tap or BOOT while empty, an empty lit boot). While the
    battery is empty only the last one lights; the schedule never does. At night only a tap or BOOT lights
    it; the schedule's own lit wakes are the wake time, bedtime (untucked) and school end;
  - **dark boots** (`s_darkBoot`) draw no frame and never write a backlight above 0: `setup()` ends in `enterDark()`
    with `power::Idle::startDark`. They are the nightly time check and the clock retry (the `RTC_NOINIT` record
    `s_powerRec`, trusted only after `ESP_RST_SW`), and an unexpected reset (panic / WDT / brownout) inside the
    night window by the kept clock. Power-on (also an EN reset) and settings restarts light. Any boot inside the
    night puts the pet to sleep at once (`Pet::sleepNow`: no fresh wake window, no need change);
  - **nightly time check**: at `TIME_CHECK_MIN` (03:00, inside the night window), dark with a known clock,
    `powerDarkPoint` saves, writes the record and `esp_restart()`s instead of sleeping; the quiet boot re-syncs NTP
    and logs `[power] clock drift ±N s over H h`. A lit screen postpones it to the next dark moment before the wake
    time, else that night is skipped. One function decides (`care::timeCheckUtc`, latched per night by the record's
    `lastCheckUtc`, so a clock NTP stepped back never repeats it); the dark timer only arms a future check.
    `time()` survives a software or panic reset; if NTP fails, a kept clock this chip once synced counts as known.
    `syncTime` waits for a real SNTP answer (`sntp_get_sync_status`), since `getLocalTime` returns at once on a
    kept clock. The **clock retry** (no NTP, a network stored) is the same quiet restart on `care::clockRetryDelayMs`
    (count in the record; only while Dark and in Normal mode);
  - **nightly requests** (update-notice D1, real-weather D3, school-holidays D3): on that nightly boot only, right after a real NTP answer
    and before Wi-Fi goes off, `syncTime` calls `nightlyRequests()`: the weather for the home town (when there is one),
    the holidays of the school region (when one is chosen), then the version. Never at a power-up, a clock retry or in
    setup mode. All go through `io/https_get`: one HTTPS GET
    whose body is handed over byte by byte, with a size limit. It must stay before LVGL is built (TLS needs two 16 KB
    buffers next to the Wi-Fi driver), it is skipped below a heap guard, and everything it uses is freed on return. Each
    request gets an equal part of the time left (`ONLINE_MS`, 35 s together) and never more than 18 s, so Wi-Fi is off within 60 s of the restart: DNS, connect,
    handshake and read each have a limit (DNS is resolved apart, because the client's own lookup has none). A failed
    request changes nothing and does not stop the next one;
  - **the weather request** (real-weather D1-D5): `io/weather` asks Open-Meteo for 54 hours of weather code, temperature
    and gusts at the town's position, rounded to a tenth of a degree: that and nothing else is in the request. The CSV
    goes through `core/forecast`'s parser as it arrives, which refuses the whole answer at the first strange line; no
    text from it is ever shown. Log lines: `[weather]`;
  - **the holiday request** (school-holidays D3): `io/holidays` asks OpenHolidays for 400 days of school holidays, with only
    the country, the region's code and the dates in the request. `core/holidays`'s parser reads two columns of the CSV as
    it arrives. The service sends no length and no last line break, so a cut-off line shows by its missing columns. An
    answer without holidays leaves the known list. A changed one is saved, and `loadSchedule()` reads the schedule again,
    so it counts the same morning. Log lines: `[holidays]`;
  - **the version request** (update-notice D1-D7): `update_check::fetch()` reads `UPDATE_URL`, a static file with the
    newest version number. Only an exact version number counts (`core/version`);
    it is kept in NVS, and any failure changes nothing. `setInsecure()`, so no certificate check, is on purpose: the
    answer can only make a "newer version" line appear (the address shown is compiled in, `UPDATE_PAGE`), while a pinned
    root would silently end the check when it expires, on a device nobody updates. Log lines: `[update]`. Only grown-ups see
    the news (`update_check::available()`): a dot on the picker's gear, and a box on the setup page in settings mode;
  - **BOOT short press = sleep now** (setup-deep-sleep D5, D6): the pet's `grownups::Hooks::sleep` is
    `sleepFromBoot()`. `grownups::poll` runs mid-loop, so it only latches the dark stop (`Close`, `DarkWhy::Boot`),
    and only when lit (`!s_dark`) with no stop pending: `[boot] short press: sleep`, else `[boot] short press: ignored
    (dark|stop pending)`. The next loop top closes what is open (above), the one after logs `[power] dark (boot)` and
    goes Dark through the normal dark entry (saved; a tap or BOOT wakes it as usual). `poll` does nothing while the
    settings confirm or the erase screen is open. A `-DPOWER_NO_SLEEP` build skips it (`[boot] short press: sleep
    skipped (POWER_NO_SLEEP)`): a forced Dark would light-sleep there, out of reach of the serial keys;
  - **developer**: `-DPOWER_NO_SLEEP` caps the chain at Dimmed (see the development guide's "Debug builds" for it
    and the other test flags). Every backlight write logs `[power] backlight N`.
- **Setup mode deep sleep (setup-deep-sleep D1-D3, D7)**: the exception to "light sleep only" above. Setup mode keeps
  no state worth keeping (a joined network is stored at once, the rest at Save), so it deep-sleeps and the wake is a fresh boot (when
  it sleeps: §12). One function, `deepSleep(why)` in `setup/setup_mode`, never returns:
  - **shutdown order** (D2): `stopNetwork()` stops the web server and DNS server, drops the AP or the home Wi-Fi and
    sets `WiFi.mode(WIFI_OFF)`; backlight 0, then the panel's DISPOFF + SLPIN through a `setupmode::Hooks` entry (main
    passes `display::sleep`, so invariant 4 holds); the outputs are held at their off level (GPIO21 low; 22/16/17 and 4
    high) with `gpio_hold_en` on each plus `gpio_deep_sleep_hold_en()`, because the pads would otherwise float and
    light the backlight or LED faintly; the wake sources are armed (§7); one log line
    `[setup] deep sleep (<why>): touch <armed|on release>`, `Serial.flush()`, then `esp_deep_sleep_start()`;
  - **the wake is a fresh boot** (D1): reset reason 8 (`ESP_RST_DEEPSLEEP`), through the normal boot gate (§12): first-time
    setup again when settings are incomplete, else the pet. `setup()` releases the holds first thing
    (`gpio_deep_sleep_hold_dis()` and `gpio_hold_dis` on 21/22/16/17/4), before it drives any pin. Setup mode then logs
    `[setup] woke from deep sleep (touch|boot|touch released)` after the reset-reason line (D7, from
    `esp_sleep_get_wakeup_cause()` and `esp_sleep_get_ext1_wakeup_status()`); a boot that was not a deep-sleep wake logs
    no such line.

## 4. Live species swap (AD-13)

A swap request is **latched** and applied at exactly one point — the top of `loop()`, before
`pet.update()` — as an atomic sequence, so no frame straddles two species:

1. cancel all in-flight animations + reset pose state,
2. `save::captureActive` (animal A's block), then `s_herd.store(A, pet, hatched)`: the whole `Pet`
   object goes to the herd (every-animal-alive D2), live when A is hatched (it keeps living off screen
   with its own accumulators, night level and grumpy countdown), frozen when A is an egg. Switch
   species, re-place the pet image at the new geometry (the parts arena is a fixed 72,000 B block
   allocated **once** in `setup`, never reallocated — this avoids a heap peak that would otherwise
   fail/fragment),
3. animal B: `s_herd.take(B, pet)` hands a live B back as the whole object (shown again). For an egg
   or a first pick it returns false: `pet` starts from a fresh `Pet()`, `save::loadActive` (B's block),
   then the world's levels at once (the night level, B's own school flag, the offline nap; the stage
   rate via `applyNeedRate`), so no runtime field of A leaks into B. Then attach B's part set to the rig
   (copy its RAM tier into the arena) + copy B's ball + reset anim indices,
4. restyle from B's biome (`setSkyPhase`, `ui::onSpeciesChanged`) + invalidate the scene (the layers
   read the active biome on each draw, so no objects are created/freed), then persist.

Triggered by the on-device picker (the Grove's animals button → grid → tap). A dev serial trigger exists
behind `-DDEBUG_KEYS` only.

## 5. Persistence (AD-8)

NVS namespace `"giraffe"` holds six independently versioned blobs, one feature each (they never
read or write each other); grown-up settings live in a sixth place:

| Key | Module | Content |
|---|---|---|
| `"pet"` | `io/save` | `SAVE_MAGIC = 0x6A`, v2, 104 B: active species id, last-seen UTC, one care block per registry slot (needs, poop, weight, sick/away/tucked flags, timers). A v1 (`0x69`) save is migrated once (its old `dead` flag becomes `away`). Every write captures all live animals (every-animal-alive D6): `pet` for the active slot and the herd's off-screen slots (`save::attachHerd`, attached at boot only after the herd was loaded from these blocks; never the herd's copy of the active slot), so all blocks and the last-seen belong to one moment. Off-screen decay alone does not mark the save dirty (only an off-screen sick/away/tucked/missed change does): it rides the 5-min heartbeat (and the save at each dark entry), so a power cut loses at most those minutes of off-screen decay; with a known clock the boot catch-up applies the gap from last-seen again to every hatched animal. |
| `"life"` | `io/save` | `LIFE_MAGIC = 0x4C`, v1: one record per slot (kind Unstarted/Egg/Hatched, stage, celebrated, egg warmth, name, style counters, gifts; 40 B each). |
| `"play"` | `io/play_save` | `PLAY_MAGIC = 0x50`, v2 (36 B): per slot play points, learned-trick bitmask (seven bits), best catch count, counted books. A v1 record (28 B, no books) migrates once on load (`[play] v1 -> v2`, books 0); anything else starts fresh. |
| `"grove"` | `io/grove_save` | `0x47` (`'G'`), v1 (84 B): the global powered-on minute counter, the day clock (`grove::DayClock`: anchor day, the counter and minutes into that grove day when the clock was last known, the last day fed), and one `grove::GroveState` per slot (good-care days, the star count in the upper nibble of `stars` and its day, last credited day, pending reveal; 8 B each). The layout stays v1: the four-star firmware's star bits (low nibble) are converted to a count at load (`grove::upgradeLegacy`, saved at the next write), and older firmware, which masks the upper nibble, just sees no stars that day. Written at once on a star, a credit, the `+` debug key (story 7: a played reveal); the counter and day clock alone at most every 15 min and before dark / a restart. Absent or unknown → fresh. |
| `"wardrobe"` | `io/wardrobe_save` | `0x57` (`'W'`), v1 (84 B: 4 B header + one 10 B `life::WardrobeRec` per slot, the record's layout is the format, `static_assert`ed): the highest milestone celebrated (0 none, 1..4 = day 14/30/50/100), the milestone pieces (4 bits), the ideas come true (uint16, saturating), the other styles' accessories earned (4 bits) and their grown-up care counts, and the worn choice (`WORN_AUTO` 0 = the newest gift, 1..16 a `life::Piece`, `WORN_NOTHING` 0xFF). Loaded right after `save::restoreLife` and sanitized (`life::sanitize`); absent or unknown → fresh (all zero = as before the wardrobe), written at once so the next boot loads it (`[wardrobe] fresh ...`, then `[wardrobe] load v1`). A fresh `"life"` record (new lives) and the `E` debug reset clear every slot. Otherwise written only by `wardrobe_save::commit()` on rare events (a party that gives a piece, a wardrobe choice, a present, and a grown-up's counted care toward another style's accessory: at most 4 an hour per kind, the `CareCap`); never throttled, never per frame. `[wardrobe] <species> ... (boot)` per animal at boot, the active one on the `l` debug key. |
| `"today"` | `io/today_save` | `0x54` (`'T'`), v1 (100 B: 4 B header + one 12 B `today::TodayRec` per slot, the record's layout is the format, `static_assert`ed): the grove day it belongs to, the day's scene (a visitor, wet or wind) and idea fixed at that day's first lit look, the last three seen days' scenes, the flags (visitor met, idea done, dream told) and the day before's highlight with its day (`prevHighlight` / `prevDay`, for the morning dream; fresh-days-and-wardrobe D1, D6). Loaded right after the wardrobe and sanitized (`today::sanitize`); absent or unknown → fresh (all zero: no day seen), written at once (`[today] fresh ...`, then `[today] load v1`). A fresh `"life"` record (new lives) and the `E` debug reset clear every slot. Otherwise written only by `today_save::commit()` on rare events (a day's first look or roll-over, a met visitor, a done idea, a told dream, the `&` `(` `{` debug keys); never throttled, never per frame. `[today] <species> day=D scene=S idea=I flags=... prev=0xHH@P (boot)` per animal at boot. |
| namespace `"setup"`, key `"cfg"` | `io/settings` | `MAGIC = 0x53`, v2, 308 B (4 B header + the 304 B `setup_rules::SetupValues`): Wi-Fi, child name, birthday, language, sky city, time zone, school days, each weekday's own school start and end (two arrays of seven minutes, Sun = 0, `UNSET_MIN` = compiled default), bedtime, wake time and breaks. A v1 blob (284 B, one school window for every day) is still read: `settings::begin()` converts it in RAM (`setup_rules::upgradeV1`: the single start/end goes to all seven days, every other field and the complete / holiday / seeded flags are kept; log `[setup] settings: v1 upgraded`). Nothing is written at boot: the blob is written as v2 at the next save or flag change. **Downgrade caveat:** firmware from before v2 ignores a v2 blob (its length and version differ) and opens first-time setup, so reflash forward only. Read once at boot; written only by setup mode and the dev seed. |
| namespace `"setup"`, key `"place"` | `io/settings` | The home town (real-weather D5): `MAGIC = 0x50`, v1, 152 B (2 B header + the 150 B `place::Place`, `static_assert`ed): country, name, region, postcode and position. Absent = none, then the sun times come from the time zone's city. Written only by a Save on the setup page; never logged by name. |
| namespace `"setup"`, key `"hols"` | `io/settings` | The school region and the holidays found for it (school-holidays D2): `MAGIC = 0x48`, v1, 152 B (4 B header + the 148 B `holidays::Record`, `static_assert`ed): country, kind, code and up to 16 ranges. Absent = no region. Written by a Save on the setup page and by the nightly request, only when something changed. The typed ranges stay in `"cfg"`; `settings::schedule()` puts both together (`holidays::merge`, typed ones win). |
| namespace `"weather"`, key `"fc"` | `io/weather` | A forecast (real-weather D4): 120 B `forecast::Forecast` as it is (`static_assert`ed), checked at load: its first hour, the position it is for, up to 54 hours of sky and temperature, and the highest temperature of the open grove day. Written by the nightly request and once a day for that highest temperature. A forecast for another position than the home town's is never used. |
| namespace `"update"`, key `"latest"` | `io/update_check` | The newest published version seen (update-notice D6), three 16-bit parts in one `uint64_t`; absent = none. Written by the nightly request, only when it changes. |

On boot the active id is validated against the registry (unknown → default species, no boot-loop);
each animal's block is independent. Restore is as-is: the boot catch-up (`runCatchUp`, §12) applies
the elapsed time afterwards. Care and play writes are throttled to once per 5 s (plus immediate writes
on swap and game end); a heartbeat keeps last-seen at most 5 min stale. The grove record's minute counter is
saved at most every 15 min (a power cut loses at most that much powered-on time, never a star or a credit). Registry slots are
append-only (the blobs index by slot). A factory reset erases the whole NVS.

## 6. Key invariants (keep true)

1. **core stays hardware-free** — `pet` and `core/*` and `rig/expression` compile under `env:native`; `bun native` is the safety net.
2. **No species-specific literal outside the descriptor** (paths, geometry, anchors, palette, props).
3. **Art is compiled in as const LVGL images** (RGB565A8, in flash) by `tools/cut_parts.py`: no filesystem, no PNG decode, no transparency key. Never hand-edit `src/art/*`; fix the cut config or the art and re-cut.
4. **No direct panel draws** — only the LVGL flush in `render/display.cpp` writes pixels (and only `display::sleep`/`wake`/`on` send panel sleep commands). Objects are created once at boot and only shown/hidden/moved; the exceptions are the modal panels built on open and deleted on close (the picker, the naming keypad, the wardrobe).
5. **One pet writer per frame** by priority `kick > visit > tic > emotion` (AD-5), always through `pet_view` (a grove visit rides the trick overlay: while `pet_view::visiting()` the loop writes no tic or emotion). Every species has a part set (`Species::parts` is non-null); away = `pet_view::setVisible(false)`. The rig's RAM tier lives in the parts arena, which only a species swap rewrites (the picker no longer borrows it). Foreground effects are separate LVGL objects in front of the pet and never touch its parts.
6. **Custom draw callbacks cull every primitive against the clip area** (`draw::` helpers do); after rewriting a RAM image buffer (the kick ball) `lv_image_cache_drop` + re-set src.
7. **Heap is tight (no PSRAM)** — read `usable` in the `[heap]` lines, not `free`: `free` counts ~50 KB of instruction RAM that `malloc` can't use, so `free=71800` leaves ~21 KB (a release build has ~6 KB more than one with debug keys). `minusable` adds up each memory region's own lowest point since boot, so it can read far too low, above all after a boot that went online. A screen with many pictures is one custom-draw object (`ui/memorygame`, `rig/face_icon`), not an `lv_image` per part: the memory board once took up to ~28 KB that way and restarted the device. No per-frame/per-animation big mallocs; an LVGL assert logs `[lv-assert]` and restarts. The parts arena is allocated first at boot; WiFi/NTP runs before LVGL init (the driver needs ~55 KB; started after LVGL's object tree it failed to init its rx buffers).
8. **Display on HSPI, touch on VSPI** — separate buses; upright only.
9. **Every animal defines its own food, snack + biome** (project rule — no drawn-apple fallback, no borrowed world). A missing food image (`img == nullptr`) draws nothing, so a descriptor can ship before its food art.
10. **The picker tile is the animal's face**, drawn from its part set (`rig/face_icon`, scaled, straight from flash). Built on `lv_layer_top()` on open, deleted on close; scene hidden; LVGL flex 4-column row-wrap grid, "more" paginates. A tile may also carry one 20 px badge image (`ui/pickerbadge`, §12 Herd), created after the face when a page fills and deleted with the panel; none for "no badge". The bottom row (back 104 px, "more" 80 px when more than one page, the gear 44 px) ends with the battery icon (`ui/pickerbattery`, battery-awareness D4): a non-clickable, non-scrolling 32x34 box of three plain objects (outline, tip, fill) after the gear, 290 px of row at its widest (200 px with seven animals, no "more"). Its steps and colour come from `battery::iconSteps` / `iconTone`; it is hidden while the battery is Unknown. `buildPicker()` builds it and calls `pickerBattery()`, which refreshes it after each battery read while the picker is open and logs `[picker] battery N steps <colour>` on a change; `hidePicker()` clears `s_pkBatt`, so it is rebuilt with every open and the closed pet keeps none of it. A tap on it lands on the panel, which absorbs it.
11. **Every invalidated area costs a full scene pass**, whatever its size (measured: six tiny sleep-Z areas a frame cost ~20 ms). Several small movers changing every frame are expensive: group them in one object and invalidate only on whole-pixel changes (the sleep Z's: one box, 10 fps steps, 48 → 26 ms frames).
12. **No opacity / transform / scale styles on the rig container, a parent of it, or any widget with children** (no PSRAM: LVGL would malloc a full-area draw layer). Scale only per `lv_image`; move in whole pixels at scale 256. Effects allocate nothing at runtime and take their motion from the loop clock (no `lv_anim`).
13. **One versioned NVS blob per feature** (§5); none touches another. Life records migrate forward, never reset; registry slots are append-only. A pet's stage only ever rises (`life::refresh`), so a wrong clock can't shrink it.
14. **Species swap is latched** and applied only at the top of `loop()` (§4); the arena is never reallocated.
15. **A screen on top of the home screen acts on lift and keeps its touch to itself**: wire its buttons with `taps::onTap` (`ui/taps`), call `holdTouch()` where it opens, closes or switches, and ask with `question::row` (`ui/question`: no on the left in pink, yes on the right in green, deaf for its first 0.6 s). See §3 "Touch".

## 7. Hardware (pinout)

| Function | Pin(s) | Bus |
|---|---|---|
| Display (ILI9341) | MISO 12, MOSI 13, SCLK 14, CS 15, DC 2, RST -1, BL 21 | HSPI |
| Touch (XPT2046) | IRQ 36, MOSI 32, MISO 39, CLK 25, CS 33 | VSPI |
| Backlight PWM | GPIO 21 via `ledc` ch 0, 5 kHz, 8-bit; driven low first in `setup()`, duty 0 while dark | — |
| Wake sources (light sleep) | GPIO 36 (touch PENIRQ), GPIO 0 (BOOT), both low-level | — |
| Wake sources (deep sleep, setup mode) | GPIO 0 (BOOT) through ext0, level low, RTC pull-up on (the digital pull-up is off in deep sleep). GPIO 36 (touch PENIRQ) through ext1 on its own pin, which on the classic ESP32 can only wake on all-low or any-high: `ALL_LOW` when the screen is free at entry (a tap wakes it), `ANY_HIGH` when it is pressed at entry (it sleeps through the pressure and wakes when it goes) — setup-deep-sleep D3 | — |
| Pad holds (deep sleep, setup mode) | GPIO 21 held low; 22, 16, 17 and 4 held high (`gpio_hold_en` on each + `gpio_deep_sleep_hold_en()`), so the backlight, LED and amp stay off. 16 and 17 are in the VDD_SDIO domain, which deep sleep powers down by default (their hold then sinks the green), so VDD_SDIO is kept on (`esp_sleep_pd_config(ESP_PD_DOMAIN_VDDSDIO, ESP_PD_OPTION_ON)`); released at the top of `setup()` (§3) | — |
| Battery sense | GPIO 34 (ADC1_CH6, input only): the cell through a 100k/100k divider, read at 11 dB and scaled by `BATTERY_SCALE` (`readBattery()`) | — |
| RGB LED | red GPIO 22, green 16, blue 17; common anode, lit when low: all three driven high (off) at boot; only the red ever lights, in the very-low battery blink (§3 Power) | — |
| Speaker (unused) | GPIO 26 (DAC) into the amplifier | — |
| Audio amp enable (`AUDIO_EN`) | GPIO 4, low enables the amplifier: driven high (off) at boot | — |

Touch is calibrated with raw bounds `TS_MINX/MAXX/MINY/MAXY`; the display is upright (`setRotation(3)` on the ESP32-32E board, 320×240; the 2432S028R used 1), and `touchPoint` mirrors both touch axes to match — there is no flipped build.

## 8. Art pipeline (AD-14)

`img/<species>/*.png` (clean, transparent poses; `tools/clean_art.py` preps them) is cut by
`tools/cut_parts.py` per `tools/parts/<species>.toml` into const LVGL images and a part table in
`src/art/<species>_parts.{c,h}`, plus the props (food, snack, kick ball, daydream objects) in
`src/art/<species>_props.{c,h}`. All of it is compiled into the app partition (`max_app_4MB.csv`, no
filesystem); the cut tool prints the flash total against the app budget. See the
[development guide](./development-guide.md#cut-parts-rig-species),
[part-friendly-art.md](./part-friendly-art.md) and the README's "Adding an animal".

## 9. Pet rig (pet-parts-rig)

Every animal's descriptor has a part set (`Species::parts`, a generated
`art/<species>_parts.{c,h}` `PartSet`) and is drawn by `rig/pet_rig` from separate parts, through
the `pet_view` seam. The panda is the reference cut (`tools/parts/panda.toml`); the others differ
in anatomy only (see the development guide's cut-config notes).

**Roles and slots.** A part has a stable `PartRole` id (`rig/part_role.h`; appended, never
renumbered), a rectangle in rig space (the grown-up canvas), an `attach` (moves and scales with
the HEAD or the BODY) and a tier (`ram`). The panda's cut (`tools/parts/panda.toml`) has these
roles:

| Group | Roles |
|---|---|
| base (required) | `body`, `head`, `pupil_l`, `pupil_r`, `closed_l`, `closed_r`, `mouth_smile`, `mouth_open` |
| drawn-in eyes | `eyes_star_l/r`, `eyes_sad_l/r`, `eyes_hungry_l/r`, `eyes_tired_l/r`, `eyes_bored_l/r`, `eyes_read_l/r` |
| mouths | `mouth_grin`, `mouth_frown`, `mouth_wavy`, `mouth_o`, `mouth_tongue`, `mouth_flat` |
| extras | `sweat`, `sick_face`, `dirt_face`, `dirt_body`, `fly`, `book`, `sleep_gear`, `tail` |
| kick bodies | `body_kick1`, `body_kick2` |
| reserved | `ear_l`, `ear_r` (not cut for the panda: its ears are part of the head) |

The rig owns one transparent full-screen container and 15 slot `lv_image`s, created once, back
to front: tail, body, dirt_body, book, ear L/R, head, sick_face, dirt_face, eye L/R, mouth,
sweat, sleep_gear, fly. An expression or animation only re-points a slot at another role's
descriptor (`lv_image_set_src`), moves it whole pixels, or scales it (proportions, the half-blink
squash). Nothing ever sets opacity or a transform on the container (no layer buffers without
PSRAM). A per-slot cache of the last position and scale means an unchanged frame invalidates
nothing.

**Expressions** (`rig/expression.cpp`, pure, native-tested): `expressionFor(emotion, roles)`
gives eyes, mouth, extras and motion (breathing speed, blink, head drop, follow, hop, fly buzz).
A missing special eye set falls back to the pupils, a missing mouth to the smile, a missing
extra to nothing. Its switch is exhaustive with no `default:` and builds under `-Werror=switch`, so a
new `Emotion` fails `bun native` until it gets a row.

| Emotion | Eyes | Mouth | Extras |
|---|---|---|---|
| Happy | pupils | smile (idle: grin) | — |
| Excited | star | open | — (a hop on entry) |
| Hungry | hungry | o | — |
| Thirsty | tired | tongue | sweat |
| Bored | bored | flat | — (head 1 px lower) |
| Sad | sad | frown | — (head 2 px lower) |
| Sick | pupils (slow) | wavy | sick_face |
| Dirty | pupils | smile | dirt_face, dirt_body, fly (buzzing) |
| Sleepy | closed (under the mask) | smile | sleep_gear (slow breath, no blink/follow/mouth) |
| Reading | read | smile | book (no follow) |
| Grumpy | bored | frown | — |

**Animations** (`pet_view` → rig):

| Writer / animation | Rig behaviour |
|---|---|
| idle rotation `happy` / `happy2` / `happy3` | neutral / a 2 px lean + glance to alternating sides / the grin |
| tic `blink` | `blinkNow()` (the rig also blinks by itself, sometimes twice) |
| tic `ears_up` / `ears_down` | ears ±2 px if the set has ears, else a 2 px head hop up and back |
| tic `tail_left` | the tail part shows for the tic |
| kick `showSpecial(Kick1/Kick2)` | the body slot shows `body_kick1/2` on the kick timing; the head stays rig-driven |
| eat / drink | the pupils watch the item drop; the mouth closes, opens as it arrives, then opens and closes once per bite |
| play: butterfly / bubbles / kick | the pupils watch the butterfly / the newest bubble (mouth open) / the ball |
| clean | the pupils watch the first sparkle |
| thought bubble (wish / daydream) | a glance at the bubble |
| sleep | the Sleepy expression; the Z's rise from beside the head, clear of the sleep gear |

Animation cues are per frame (`pet_view::lookAt(x, y, prio)`, `pet_view::mouthCue`), set by
`anim::show*` / `main.cpp` and cleared after each `pet_view::tick()`. A finger always wins over a
look target. While an animation watches its prop, the open pupils show even over drawn-in eyes
(eating and playing happen while Excited, whose star eyes cannot follow anything).

**The arena.** The rig owns one 72,000 B block: `attach()` copies the RAM-tier parts (base parts plus the promoted star eyes and
grin, 65,556 B for the panda) into it, largest first, 4-byte aligned, ~9.5 ms. Everything else
draws straight from the const flash arrays. Only a swap touches the arena: it detaches and
re-attaches. The picker draws its faces from flash and leaves the arena alone.
If the RAM tier does not fit, the rig logs `[rig] arena too small` and draws everything from
flash (slower, still correct).

**Anchors.** `pet_view::anchors()` returns the live mouth (the smile's centre on the head) and
derives the food drop, sleep-Z path and thought bubble from the live head top and half-width,
so they track breathing, lean and proportions; the descriptor's fixed anchors are the fallback
while the rig is not placed. `petHeadAnchor(x, y, halfW)` (in `anim/pet_view.h`) is the public head
anchor; it returns false while the pet is hidden.

**Motion overlay.** `PetRig::setMotion` applies one held pose (whole-pixel pet and head offsets, ear / tail / face
cues) on top of the emotion; `pet_view` has one slot for it, used by a trick (`pet_view::trick`) or a grove visit
(`pet_view::visit`, §13), never both: starting one replaces the other, and `tricking()` covers both. The last pose
of every table is identity, so the pet returns exactly to its spot.

**Proportions.** `setProportions({body, head, eye, width}, tweenMs)` tweens all four with
smoothstep, feet planted, and lands exactly on the target; at exactly 1.0 every part is a plain
blit again. `life::stageProfile` supplies body, head and eye per life stage (§11); the `--baby`
sim flag and a debug toggle use the baby preset.
`width` (visible-weight, from `care::bodyWidth(weight)`: 0.85 at 10, 1.25 at 40) stretches the body
sideways on top of `body`: the `body` and `dirt_body` slots (kick bodies included) and any other
BODY-attached part whose rectangle straddles the feet line (the book, whose holding paws are drawn in)
scale their x and their `scale_x` about the feet line, and the neck's x offset from the feet widens
with them. A BODY-attached rider off to one side (tail, body-attached ears/crest) keeps its scale and
moves by `edge × (width − 1)`, where `edge` is its rectangle's edge nearest the feet line, so it stays
touching the body. HEAD-attached parts only follow the neck. Weights 18..22 give
exactly 1.0, so the usual grown-up stays a plain blit. The sim's `--width F` sets it.

Debug (`-DDEBUG_KEYS`): a `[rig]` line every 3 s (whole-refresh ms, the pet's own draw ms, heap),
`[rig] head anchor` once a second (10×/s while tweening), `[rig] idle <pose>`; keys `e` (emotion
override), `a` (away), `w` (a 10 s synthetic finger sweep); the full key list is in the development guide's
"Debug builds". Measurements:
`openspec/changes/archive/2026-12-04-pet-parts-rig/measurements.md`.

## 10. Candy chrome (candy-redesign)

The controls have one shared look, owned by `src/ui/theme.{h,cpp}`: the palette tokens,
the shared `lv_style_t`s and the three Fredoka bitmap fonts (12/14/20 px, `src/ui/fonts/`,
regenerated by `bun run fonts` from `assets/fonts/Fredoka-SemiBold.ttf`; the glyph range lives
once in `src/core/font_range.h`, and `test_text` checks every `tr()` string against it).
`theme::init()` runs in `setup()` before any control; `theme::setNight()` is driven from
`setSkyPhase()` so the chrome flips with the sky. Nothing else hard-codes control colours.

Icons are const RGB565A8 arrays in flash (`src/ui/icons.{c,h}`, generated by `bun run icons`
from `img/ui/*.png`; `bun run icons:draw` redraws the sources), so no filesystem is needed.

The bottom row is `src/ui/actionbar.{h,cpp}`: round 36 px buttons built from one list, each inside
a transparent hit container that tiles y 196-240. The bar has **pages** (grove-and-rooms D3): each
`ActionDef` carries a page bitmask (`actionbar::onPage(p)`), and one page is shown at a time. The rooms use
page = `rooms::Room` plus a sixth page for the Grove while the pet is away or at school:

| Page | Buttons, left to right (`ui::Btn`) | Touch box each |
|---|---|---|
| Bedroom (0) | `BTN_BEDTIME` (moon), `BTN_BOOK` (starts reading), `BTN_WARDROBE` (hanger, opens the wardrobe) | 106-107 x 44 |
| Bathroom (1) | `BTN_CLEAN` (the sponge bath), `BTN_MEDS` | 160 x 44 |
| Grove (2) | a reserved 224 px strip for the star widget (`reserveLeft`), `BTN_ANIMALS` | 96 x 44 |
| Kitchen (3) | `BTN_FEED`, `BTN_DRINK` (both rest), `BTN_SNACK` | 106-107 x 44 |
| Games corner (4) | `BTN_CATCH`, `BTN_MEMORY`, `BTN_QUICK` | 106-107 x 44 |
| Grove, away (5) | `BTN_HOME` (call-home), `BTN_ANIMALS` | 160 x 44 |

A page's buttons share the row (minus its reserved strip) evenly in list order; more than six on a page logs
an error and keeps the first six. Every button is built at boot, hidden; `setPage(p)` only shows and hides
(and moves the one button on two pages, animals, by overwriting its existing pos/size props), so a room
change allocates nothing. `main.cpp` `barSync()` picks the page from the room and the pet's presence; it runs
from `onRoomChange`, from `roomsSync()` (the Grove's page flips with no room change when the pet leaves or
comes home) and at boot. Ids are global, so `setIcon`, `setLatched`, `setRest`, `nudge` and `setAvailable`
work whichever page is shown; `hitRect(id)` is empty for a button that isn't shown.
`setVisible(false)` (egg, games) composes with the page. The build logs each page's boxes
(`[actionbar] page 3: id 0 0-105 (106x44) ...`) and each switch (`[actionbar] page N`).

- **Animals** has no icon (`ActionDef.icon = nullptr`): `main.cpp` `animalsFace()` builds the active
  animal's face into `actionbar::circle(BTN_ANIMALS)` with `rig/face_icon` (as the picker tiles), at boot and
  after a swap only. One tap opens the picker (Normal mode, not an egg; also while away).
- **Marker** (every-animal-alive D9): `ActionDef.marker` (set on Animals only) builds one plain 10 px dot
  (`theme::PINK_DEEP`, radius full, no opacity, no children) as a child of that button's **hit container**, not
  of the circle, so it does not sink with a press (invariants 11, 12). It sits on the circle's top-right rim and
  is re-placed by `moveSlot`, because Animals is 96 px wide on the Grove page and 160 px on the away page, so it
  shows on both. It is built hidden at boot; `actionbar::setMarker(bool)` caches the state and touches LVGL only
  on a change (`build()` resets the cache with the dot). `main.cpp` `applyStatus()` sets it every pass from
  `s_herd.othersNeedCare(pet.night())`, so a change shows within a frame of the herd's state changing.
- **"Not now"** (`setAvailable(id, false)`): pale, not grey. The circle, its rim and the icon are mixed 60 %
  (`theme::NOT_NOW_MIX`) toward `theme::NOT_NOW_PALE` (cream) by recolouring, with no ring; need-pacing's
  rest stays grey with a filling ring. One painter, `paint()`, owns the three looks (normal, resting, not now)
  and runs only when the look changes; every button's `translate_x` and image recolour are seeded at build.
  `main.cpp` `applyStatus()` drives it each frame (actionbar ignores a non-change): medicine is offered while
  sick, bedtime in the night window before tuck-in. A press on a not-now button only wiggles it (`nudge`) and
  the pet says why with a picture: a sun (not bedtime yet), a moon (already tucked in), a heart (I feel fine).

### Adding an action
1. Draw/add the icon: a PNG in `img/ui/` at 4x the target size (20 px icon = 80 px PNG), a row in
   `ICONS` in `tools/ui_icons.py`, then `bun run icons`.
2. Add an id to `ui::Btn` (`src/ui.h`), one `ActionDef {id, &icon_xxx, theme::COLOR, rests, actionbar::onPage(room)}`
   to `ACTIONS[]` in `src/main.cpp` (at most six per page; the page spreads them evenly in list order) and a
   `case` for its id in `onButton`. `rests = true` gives the button a rest ring (§12 "Rests"); `main` owns
   the timer. If it can be "not now", drive `actionbar::setAvailable` from `applyStatus()`.
3. Look-check without the board: `bun run sim -- --shot x.png --species panda` draws the real bar, the
   Kitchen page by default (`--page N` another room's, `--not-now ID` a pale button, `--rest drink,10` a
   resting one, `--pointer X,Y --press` taps it, `--latch ID` shows the ring, `--night` flips the theme); keep
   `SIM_ACTIONS` in `tools/sim/app.cpp` in step with `ACTIONS[]`.

### Top bar, effects and the exported effect API (groups 3-6)

All three modules are LVGL-only (the simulator builds them), created once at boot, and never
allocate at runtime: motion is computed from the loop's clock in `tick(now)` (no `lv_anim`, no
layers: particles use plain image opacity, the bubble and banner use translate/position only).

- **`src/ui/hud.{h,cpp}`** - the 26 px top bar (`hud::build(screen)`, after the scene).
  `hud::setName(const char*)`, `hud::setAge(const char*)`, `hud::setBadge(const char*)` (null or
  empty hides age/badge; the name shrinks first, the four care meters never move),
  `hud::setNeeds(const uint8_t v[4], uint8_t lowThreshold)` (hunger, thirst, fun, hygiene; a low
  need's icon also hops) and `hud::tick(now)` for the hop. `hud::onMeterTap(fn)` makes each meter a shortcut
  (`fn(0..3)`, see Rooms).
- **Care meters** (need-pacing D6): each need is a 12 px icon (`need_*_12`) + a 30×8 px bar in a 46 px
  slot (the width the meters always had, so the bar layout and the name truncation did not change). The bar
  is a track and a fill, both plain childless `lv_obj`s (radius 4) created once. `core/meter.h` (pure,
  `test_meter`) gives `meterFillPx(v, width)` (0 for 0, a 3 px stub for the
  first points, else proportional to v) and `meterLevel(v, lowThreshold)` (Low < 30, Mid < 60, else Ok).
  The fill colour is the theme's `METER_LOW` (red) / `METER_MID` (sun) / `METER_OK` (green); the track is
  the `meterTrack` style (`METER_TRACK_DAY` / `METER_TRACK_NIGHT`), which flips with the top bar in
  `theme::setNight`. `setNeeds` touches LVGL only when a fill's pixel width or level changes (Hunger moves
  its bar 1 px about every 13 min); 0 hides the fill, leaving only the track. The red is a meter colour in
  `theme.h`, so nothing else hard-codes a colour; it replaces the old "never turns red" rule on purpose.
- **`src/ui/fx.{h,cpp}`** - `fx::build(sceneRoot)` (8 particle images + the bubble, after the
  kite and the visitor's front twin) and `fx::buildBanner(screen)` (after the action bar). Then:
  `fx::burst(Particle, x, y, n, spread = 30, Motion = Auto)` (Heart/Star rise, Spark twinkles,
  Flake/Petal/Leaf/Drop fall, `Motion::Blow` crosses the scene from the left; a burst takes free slots, then evicts ambient ones),
  `fx::setWeather(on, kind, motion)` (the day's weather, fresh-days-and-wardrobe D7: while on it replaces the
  season's `setAmbient` drift in the same 6 live slots and the same `pauseAmbient` hold; rain's drops spawn every
  190 ms and fall straight in ~1.1 s, wind's leaves every 520 ms; off gives the season back),
  `fx::say(icon16, text = nullptr)` + `fx::speaking()` (2.5 s picture bubble beside the head; where it crosses the
  arrow tabs' band y 86-142 it stays inside x 32-288, flipping sides, and when neither side fits it sits above the band),
  `fx::banner(text, Burst = None, holdMs = 1700)` (queue of 3, texts to 48 bytes, wraps to two
  lines, 4th request logged and dropped), `fx::tick(now)` (once per loop, before
  `lv_timer_handler()`), `fx::pause(on, now)` (the picker), `fx::clear()` (species swap, the pet
  leaving), `fx::seed()`, `fx::setHeadAnchor(fn)`.
- The bubble's head anchor is injected: `main.cpp` installs `headForFx` (the rig's
  `petHeadAnchor`, else the descriptor's `sleepX0/sleepY0` with halfW 0); the simulator installs
  the rig's own.
- **`src/ui/decor.{h,cpp}`** (seasons, special days, birthday; the date logic is the pure
  `core/season.{h,cpp}`: `season::decorFor(month, day, bdayMonth, bdayDay)` -> ambient, special, greet).
  `decor::build(sceneRoot)` runs inside `ui::buildScene` right after the trees (behind clouds, poop,
  grass and the pet) and makes one full-screen custom-draw layer (snow drifts, bunting, Christmas
  lights; only the lights strip is invalidated, every 600 ms) plus the cake and pumpkin `lv_image`s.
  `decor::setDate(month, day)` applies the decor + `fx::setAmbient(on, kind, motion)` (snow, petals and
  leaves fall, February hearts rise: at most 6 live ambient particles, free slots only, a burst evicts
  them) and arms that day's greeting. `decor::tick(now, canGreet)` fires it once per date (RAM only: a
  restart re-greets) as `fx::banner` + burst: `BdayNamed`/`Bday` (hearts + two stars) or `NewYear`
  (stars). `main.cpp` calls `setDate` only when the clock is synced (so an offline boot shows no
  seasons) and again when the date changes. The birthday and the child's name come from
  `decor::dateKnown()` / `decor::snowSeason()` report the date `setDate` last gave (the `J` override too); main
  resolves the wet day from them (`today::weatherOf`). `decor::birthdayInfo` = `settings::birthday()` /
  `settings::childName()` on the board
  (`setup_rules::birthday`: the stored date, else `CARE_BIRTHDAY_*`, which is 0 = none by default;
  no stored birthday means no birthday, never a 1 Jan placeholder); `decor::setBirthday` overrides it (simulator, tests).
- **`actionbar::setIcon(id, icon)` / `actionbar::setLatched(id, on)`** and the `ACTIONS[]` list
  are described above; `setRest` / `nudge` / `tick` are in §12 "Rests".
- Care rewards live in `main.cpp` `rewardFor(Reward)` (FEED/DRINK hearts at the mouth, a refused or resting press gets none, quick play stars
  over the head, CLEAN twinkles per swept poop once a bath completes); the DEBUG_KEYS care keys call it too. CLEAN no longer
  cleans at once: it enters `Mode::Bath` (`ui/bath.*`: sponge, bar, bubbles; `bath::tick` returns Complete, which calls `pet.clean()`).
  Touches on the pet come from the `ui/pethit.*` hit object through `onPetEdge` (rub = cuddle beats, tap = hop).
  Debug key `c` toggles the bath (it used to clean at once). Debug keys
  (build with `-DDEBUG_KEYS`): `q` burst, `y` bubble, `n` four banners at once ('b' stays tuck-in),
  `J` cycles a date override (10 Jan, 5 Feb, 10 Apr, 4 Jul, 30 Oct, 24 Dec, 1 Jan, the birthday, off;
  the spec's `D` was already "force day"; needs a synced clock).
- Sim: `--bath PCT[,X,Y]` (the sponge bath) and `--burst-at X,Y` (the particles at the finger), `--needs H,T,F,C`, `--name/--age/--badge`, `--burst heart|star|spark`, `--say [TEXT]`,
  `--banner TEXT` (repeat to queue), `--date M-D` (the date; shoots winter, February, spring, autumn, Halloween, Christmas, 1 Jan), `--birthday M-D --child NAME` (set before the date), `--lang nl|en`; interactively `b y c h`. Shots run on a 33 ms/frame fake clock.

## 11. Life stages (hatch-and-grow)

- **Core:** `src/core/life.{h,cpp}` is hardware-free and native-tested (`test/test_life`): stage from
  real calendar days (baby 1-2, kid 3-4, teen 5-6, grown 7+), egg warmth, the mash-capped style
  counters and `decideStyle`, `needRateQ8` (baby x1.5, kid x1.25), `napPolicy`, `schoolExempt`, and
  `stageProfile` (rig proportions per stage). `main` passes plain inputs (UTC epoch, tz offset, ms).
- **Save:** NVS key `"life"` (same namespace as `"pet"`), `LifeSaveV1 { magic 0x4C, ver 1, pad, LifeRec[8] }`
  by registry slot (324 B), own dirty flag written by `save::tick`. Care (`"pet"`, v2) and life never read
  or write each other. A future `"life"` version migrates its records forward; unknown data = fresh
  records (panda `Egg` and made active, others `Unstarted`).
- **Boot order:** `syncTime` -> `save::restore` (care) -> `save::restoreLife` -> `lifeRefreshAll`
  (clock adopt + stage recompute for every hatched slot; a raised stage leaves a party pending) ->
  UI -> `updateDayNight` -> `runCatchUp`. `awakeMin` (no-clock fallback) ticks once a minute.
- Serial: `[life]` lines (`fresh`, `load v1`, per-slot dump, `stage ...`).
- **The party gate:** `stage > celebrated` alone never plays it; it waits for home + awake + a touch on the plain
  home screen (`s_mode == Normal`; the naming keypad likewise waits for Normal and no party). Until it plays the rig
  stays at the `celebrated` stage's size and the gift is not worn; needs already follow the real `stage`. The commit
  (`celebrated`, gift bits for every skipped stage, save) happens at the gift pop, so a power cut mid-party replays it.
  The worn piece is `life::wornPiece(gifts, wardrobe record)`: the child's choice (`WardrobeRec::worn`, "nothing"
  included), else the newest milestone piece, else the newest gift (the highest `gifts` bit, exactly the old
  `wornGift` when there are no milestones). A party that gives a piece sets `worn` to it (`life::newestGiven`) and
  commits the `"wardrobe"` blob before the life record. `ui/gift.cpp` draws it procedurally at `petHeadAnchor`
  (`gift::drawPiece`, head units, one culled custom-draw object sized to the piece's `pieceBox`).
- **The wardrobe** (fresh-days-and-wardrobe D8): `BTN_WARDROBE`, the Bedroom's third button, is not now unless the
  animal is hatched, owns a piece (`life::ownedMask`), is home and awake (`wardrobeAllowed()`: napping, night sleep
  and the stage nap count as asleep, the idle doze does not); a pale tap only wiggles it. A tap enters
  `Mode::Wardrobe`, whose enter/exit build and delete `ui/wardrobe` on `lv_layer_top()`: a full-screen transparent
  root that absorbs taps and a cream panel over y 136-240, so the pet's head stays in view. `wardrobe::tilesFor`
  (no LVGL) lists the tiles: "nothing", the owned pieces, the milestone pieces still to come ("?" and `AgeFmt`
  "dag N"), the next idea piece (seven dots, `ideasDone % 7`, while fewer than six are earned), then the other
  styles' accessories (D10): for a hatched grown-up with a settled style (`wardrobeStyle()` in `main.cpp`, the gate
  `life::notePractice` counts under) one locked `Practice` tile per other style not earned yet, the care button's
  picture (an `lv_image` child, made when a page first needs one) over a progress bar drawn in the tile's custom
  draw (`styleCount / practiceNeed`), else before grown-up one `Grown` tile ("?" and "dag 7"); a new `TileKind`
  appends there. Eight 60 x 46 tiles a page (each a styled box with one culled custom-draw child calling
  `gift::drawPiece`, the piece centred by its `pieceBox` and scaled to fit), a close button and a next arrow
  (drawn, Fredoka has no arrow). A tap on an owned tile calls back into `main.cpp`, which sets `worn`
  (`WORN_NOTHING` for "nothing"), commits `"wardrobe"` only when it changed and pops the piece on
  (`gift::wear(p, now, true)`); a locked tile wiggles (whole pixels from `wardrobe::tick`, no `lv_anim`). Every
  other loop branch that needs Normal (the party, the reveal, bubbles, flourishes, naps, cuddles, room tabs, the
  picker) waits, and `powerBusy()` holds the idle chain; the needs keep running (only games freeze the clock). It
  closes on its button, a swap or the dark stop (both leave every mode), when the pet leaves or falls asleep, and
  after 60 s without a touch (`WARDROBE_IDLE_MS`). Logs: `[wardrobe] heap N before open`, `... open: ...`, and
  `... closed` one `lvglPass()` after the async delete (the device check: closed within 1 KB of before open).
- **Egg and hatching (group 2):** `Species::egg` is an `EggLook` (RGB565 base + mark colour + `EggPattern`; the
  six looks live in `src/species/egg_looks.h`). `src/ui/egg.{h,cpp}` is one culled custom-draw object (shell,
  shadow, pattern, shine, cracks) plus the hint label under a full-screen transparent overlay that owns the press;
  built once, hidden until needed, wobble from the loop clock (no `lv_anim`). `main.cpp`: `syncEggScreen` makes
  the screen match the active record (`Unstarted` -> `Egg`, egg screen, or the pet at its stage's proportions),
  `eggTick` runs `life::eggStep` every 250 ms (cracks at 33/66/90, progress saved on each crack and every 5
  points), `hatchNow` bursts, shows the baby at `stageProfile(Baby)` instantly and sets the needs full. While the
  egg screen is up `pet.update` and the active pet's boot catch-up are skipped (the off-screen hatched animals
  still tick and catch up, every-animal-alive), the action bar and top bar are
  hidden (`actionbar::setVisible`, `hud::setVisible`), the picker is off, and school never applies
  (`life::schoolExempt`). `pet_view::setProportions` applies `life::stageProfile(celebrated)` at boot, on swap
  and at hatch. A round back arrow (`taps::backArrow`, top left, above the overlay so it never warms the egg) shows
  once any animal has hatched: `eggBackTarget()` is `s_beforeEgg` (RAM, set by the swap onto the egg), else the first
  hatched slot, and the tap latches a normal swap. Sim: `bun run sim -- --shot X.png --species duck --egg 70
  [--egg-back]`.
- **Naming and the picker (group 3):** the name rules (letters only: A-Z, a-z and e-acute e-grave e-circumflex
  e-diaeresis a-grave c-cedilla i-diaeresis o-diaeresis u-diaeresis; at most 8 *letters*, never bytes; stored
  "first upper, rest lower") are pure in `core/life` (`nameAppend`, `nameFrom`, `nameBackspace`, `setName`).
  `src/ui/namepad.{h,cpp}` is the keypad: an LVGL buttonmatrix (Belgian AZERTY + an accent pad) and three buttons
  on `lv_layer_top()`, built on open and deleted on close. `lv_keyboard` / `lv_textarea` stay disabled. `main.cpp`
  `scheduleNaming` arms it 2.3 s after hatching, at boot and after a swap for a hatched-but-unnamed animal; while
  it is up `loop()` takes the picker's early return, the hold on the name is off and the party gate needs a name.
  OK builds the question "Heet ik ...?" (`question::row`) over the keys; only its yes calls main's `onNamed`. A 3 s
  hold on the name (`hud::nameRect()`, read raw; `hud::setNameHeld` turns it pink) opens the same keypad with the
  current name and a back arrow (`openRename`); closed by the idle chain it stays closed, a new pet's reopens.
  `refreshHudName()` feeds the top-bar name slot. Picker tiles show `LifeRec::name` (else `displayName`);
  unhatched animals draw `egg::drawIcon` in their `EggLook`; a species without a parts rig is a dimmed egg that
  ignores taps. Sim: `--namepad [TEXT] [--accents] [--rename] [--ask]`, `--egg-ask`,
  `--picker-names`.

## 12. Care rules and setup mode (kind-care-rules, first-time-setup)

- **Rules live in `Pet`** (core, native-tested); `main` only feeds wall-clock facts (UTC, local time,
  school/night flags). The pet never dies: after 2 world-hours at Hunger/Hygiene 0 it is sick, after 24 sick
  hours it goes to grandma's (`away`, world paused, rig hidden through `pet_view::setVisible(false)`),
  and HOME returns it with every need at 50 or more. Needs, poop, sick timers and weight drift run on world
  time: paused at night and at grandma's, 1/4 speed at school. `care::Schedule` (bedtime, wake, school days, a school
  start and end per weekday, typed and found holiday ranges) comes from `core/care` defaults overridden by `settings`.
- **Need decay** (need-pacing D1): each timed need loses 1 point per its own interval (`Pet::DECAY_MS`,
  one runtime accumulator each, not saved): Hunger 4.0 min (empty in ~6 h 40), Thirst 2.7 min (~4 h 30),
  Fun 4.8 min (~8 h). Hygiene has no timer; it drops 15 per poop tick (every 70 min). The stage factor
  (`rateQ8_`: baby ×1.5, kid ×1.25) shortens every interval alike. `update()` and `catchUp()` both walk each
  need's own interval (the catch-up floor stays 25), and the wish (< 40), low (< 30) and sad (< 15) lines are
  unchanged. A meal sets Hunger to 100, a drink adds 50 Thirst, play adds 25 Fun. No save change: the
  accumulators are runtime-only, so old saves load as they were.
- **Weight drift** (visible-weight D1): weight (10..40, start 20) moves 1 step toward `WEIGHT_START` (20) per
  `Pet::WEIGHT_DRIFT_MS` = 2 h of world time, never past it; 20 stays 20. A snack (+2) and play (-1) add on top.
  `driftWeight()` is fed the same `worldMs` as the needs: in `update()` after the grandma/night early
  returns and the school 1/4 slowdown (so it pauses and slows with them), and in `catchUp()` as one
  division with no floor. No stage factor. `weightAccum_` is runtime-only like the need accumulators
  (a reboot loses at most 2 h of progress); `CareState` and the save are unchanged.
- **Refusal** (need-pacing D2): `Pet::FULL_AT = 80`. `refusesFood()` (Hunger ≥ 80), `refusesSnack()` (Hunger 100: a treat
  fits until the tummy is completely full) and `refusesDrink()` (Thirst ≥ 80) are pure stat checks; `meal()`, `snack()` and `drink()` return `bool` (true = taken, false =
  away or refused) and a refusal changes nothing, so there is **no `careHook()`**: no Excited window, no wake of
  a sleeper, no recovery count (a sick pet stays sick, a refused meal at night keeps `nightSleeping()`). In
  `main.cpp` `refused(Refuse::Meal|Snack|Drink)` is asked **first** on every feeding path (FEED, DRINK, the
  snack button, the debug keys `f`/`x`/`d`), before `wakeFromStageNap`, `careNote`, the eat/drink
  animation, the reward and the rest. It says `fx::say(need icon, SayFull | SayNotThirsty)` and logs
  `[care] refused meal|snack|drink`; away is not a refusal (a silent no-op). A need under 80 is never
  refused, so the wish and low zones are always feedable.
- **Morning appetite** (need-pacing D3): `Pet::morningAppetite()` lowers Hunger to
  `MORNING_HUNGER = 25` and Thirst to `MORNING_THIRST = 30` when higher (Thirst drains faster, so starting 5
  higher keeps the pet hungry with a food wish until breakfast; Fun and Hygiene untouched); a no-op at grandma's; not a care action. Two
  triggers, never both for one wake (the first `setNight()` after boot is level-only, and the rule is
  idempotent):
  - **Wake edge:** `setNight()`'s day branch, a real night-to-day edge, latches `wokeUp_`. `main` reads
    `pet.takeWake()` every loop pass **after** `chargeCare` and the care-flag refresh (so the night was charged
    as night, §3) and before any early return, so the dark device's timer-wake pass and the pre-dark refresh are
    covered. If the animal is hatched it calls `morningAppetite()`, marks the save dirty and logs
    `[care] morning appetite`. School does not matter: the pet woke that morning either way. The `N` then `D`
    debug keys make the same edge.
  - **Boot:** the pure `care::wakeBetween(schedule, lastSeenUtc, nowUtc, tz)` (O(1), `test_care`) says whether
    a wake time lies in `(lastSeen, now]`; false for an unknown last-seen, no night or now ≤ last-seen.
    `runCatchUp` applies the rule after the catch-up and before the save when it is true, to every hatched
    animal: `s_herd.morningAppetite()` for the off-screen ones, `pet.morningAppetite()` for the active one when
    it is hatched and not at grandma's (`[care] morning appetite (boot)`). A clock-unknown boot skips it.
- **Rests** (need-pacing D4, D5): after a *taken* meal FEED rests for 5 min (`FEED_REST_MS`); after a taken
  drink DRINK rests for 3 min (`DRINK_REST_MS`). The snack never rests.
  `core/rest.h` is a pure, wrap-safe timer on the `millis()` clock (`start`, `ready`, `progress(now, steps)`,
  `clearIfReady`; `test_rest`); `millis()` keeps running through light sleep, so a rest is real time. `main`
  owns the two (`s_feedRest`, `s_drinkRest`; `restFor(button)` maps FEED and DRINK to their rest). They are runtime-only (a restart clears them) and start only after a taken
  action: never on a refusal, an away no-op or a debug key (the keys ignore rests too).
  - **Press order** in `onButton`: the **not-now gate** (a pale button: `nudge` + the picture bubble, return)
    → bedtime (toggle) and animals (the picker) → the **rest gate** (at home, a resting
    FEED/DRINK press only calls `actionbar::nudge` and returns: it does not end a bath, show a refusal
    or say anything) → `setMode(Normal)` → call-home (also while away) → `refused()` → `wakeFromStageNap` →
    the action → start the rest.
  - **Ring** (`ui/actionbar`): a button built with `ActionDef::rests` (FEED, DRINK) gets a
    hidden `lv_arc` at boot (`RING` 42 px, 3 px wide, rounded, no knob, not clickable; ink at 20 % for the track,
    `theme::ringFor` (a saturated green / blue of the button's colour) for the indicator; `LV_USE_ARC` is on in `include/lv_conf.h` for it). It is a child
    of the **hit container**, not of the circle: the circle has a child (invariant 12), and the ring must not
    sink with the pressed circle. Each loop `main` pushes `Rest::progress(now, REST_STEPS)` (24 steps, 15° each)
    through `actionbar::setRest(id, step)`. Below 24 the ring shows, filled clockwise from 12 o'clock, the
    button is greyed out: the circle's bg and rim switch to `theme::REST_GREY` / `REST_GREY_RIM` (plain colours, no
    opacity) and the icon is recoloured 80 % toward `REST_GREY_ICON` (`image_recolor_opa`; the image has no
    children, so invariant 12 holds). At 24 the ring hides and the normal
    look returns. LVGL is touched only when the step changes (every 12.5 s over 5 min, 7.5 s over 3 min), in
    line with invariant 11; `translate_x` and the image recolour are seeded at build so later writes overwrite instead
    of allocating. `nudge(id)` + `actionbar::tick(now)` give a 300 ms wiggle of the circle (`translate_x`
    -2, +2, -2, 0 px, whole pixels like the pressed sink) from the loop clock, no `lv_anim`. Sim: `--rest feed|drink,STEP`.
- **Every care action has a room** (grove-and-rooms; there is no context button): call-home on the Grove's away
  page, medicine in the Bathroom (offered while sick, else "not now"), bedtime in the Bedroom (offered in the
  night window before tuck-in, else "not now"), the snack in the Kitchen (always, at home). Bedtime opens
  `ui/bedtime` (blanket + lamp, drawn over the Bedroom's bed: the pet stands in front of the headboard), whose lamp
  tucks the pet in and dims the screen; an untucked night makes the morning Grumpy.
- **Boot catch-up** (`care::catchUpWorldMs` + `Pet::catchUp`, only with a synced clock): night 0, school 1/4, capped at 4 world-hours, never below 25.
  It covers every hatched animal (every-animal-alive D7): `runCatchUp` first runs `s_herd.catchUp(worldMs)`
  (grandma's skipped), then the active pet unless it is an egg or at grandma's, then one save (each write stamps
  a fresh last-seen over every block, so nothing is written before the herd has caught up). Only the active pet
  says "I napped". `[herd] caught up` lines follow; `K` runs the same path.
  Without NTP there is no school, night or catch-up, and the pet naps after 2 h untouched.
- **Holiday mode** (first-time-setup D14, every-animal-alive): applied once at boot, after the herd is loaded and
  before the catch-up: `s_herd.sendAllAway()` plus the active pet when hatched (both set `away` only, through
  `restore`). An egg stays as it is; with nothing hatched the option just clears. Saved, then cleared;
  `[setup] holiday mode: N animals went to grandma's`.
- **Herd** (every-animal-alive D1, D3, D5, D9; `core/herd`, `test_herd`): every hatched animal lives, on screen
  or not. `main`'s `pet` is the active animal; `herd::Herd` holds one live `Pet` for every other hatched slot
  (`herd::MAX_SLOTS` = 8, the one per-animal slot count; `save.cpp` asserts it). They are whole objects, so each
  keeps its own accumulators, school remainder, night level and grumpy countdown, and runs the exact same
  `Pet` rules. An egg or an unstarted animal is not live and stays frozen.
  - **One rule for inputs:** every world-clock input goes to `pet` and the herd. Each `herd.` call sits next
    to its `pet.` call: the care tick (`update`, the same <= 60 s steps), night (`setNight`, which applies
    morning appetite on the wake edge), school and stage rate per slot, the offline nap, `sleepNow`, the boot
    catch-up (grandma's skipped), call-home from school (only pets at school) and holiday mode. Every herd
    function skips the active slot and every slot that is not live. `main`'s instance is `s_herd`
    (`herd` is the namespace). `chargeCare` ticks it in the same steps as `pet`: an egg on screen skips
    only `pet.update`, a game skips both. The dark gap is charged through `chargeCare`, so it covers the herd.
  - **Swap:** `store(slot, pet, hatched)` keeps the outgoing object; `take(slot, pet)` hands a live one back
    and makes it active (false for an egg or a first pick: load it from the save). Live = hatched, so a
    pet stored with `hatched = false` stays frozen, and a hatched animal becomes live at its next swap-away.
  - **Shown:** `Pet::setShown(bool)` is runtime only, default true. The grumpy countdown counts only while
    shown. The herd unshows what it holds (`load`, `store`) and `take` shows it again, so a missed bedtime
    waits until she sees that animal; the next bedtime ends a mood that was never shown.
  - **Badges and the marker** come from one rule, `herd::badge(pet, hatched, nightWindow)`: none for an egg,
    the house at grandma's, none at school, the moon in the night window until tucked in (then none),
    else the wish. `othersNeedCare(nightWindow)` is true when any off-screen pet shows a moon or a wish. The
    night-window flag is `pet.night()` everywhere (`logHerd`, the picker, the marker). Two views: the picker
    tile's 20 px badge (`ui/pickerbadge`: the icon map and the top-right placement, shared with the simulator;
    `pickerFill` adds the image after the face, only for a badge that is not None, and deletes it when the
    page is refilled; the active tile is computed from `pet`, the others from `s_herd.at(i)` for off-screen
    slots; badges are set when a page fills and do not update live) and the animals button's marker dot
    (§10, "Marker").
  - `herd.update` returns true only when an off-screen pet's sick, away, tucked or missed-bedtime flag
    changed; off-screen meter changes do not mark the save dirty.
- **Setup mode** (`setup/setup_mode`): the boot gate in `setup()` sends a board without complete settings, or
  with a settings request (`Intent`), into a path that never builds the pet scene: the gzipped bilingual page
  (`portal.html`), first on the pet's own network and then on the home Wi-Fi, with a "Later" option; it leaves by
  restart, or by deep sleep (below). Settings come back via the picker's gear (3 s hold) or BOOT (3 s). Factory
  reset = `settings::factoryReset()` (`nvs_flash_erase()` + restart), from BOOT held 10 s or the page's reset
  form. `[env:gift]` injects no credentials; the developer `.env` only seeds `SEED_*` values.
  - **Phases** (two-step-setup D1): `SetupPhase` with its table `setupNext(phase, event)` in `core/setup_rules`;
    `enter(phase)` in setup mode brings up that phase's network, page and screen, all in one boot. Buttons and web
    handlers only latch an event (`fire`); the loop applies it, after the reply has left and outside LVGL's callbacks.

    | Phase | Network | Page and screen | Leads to |
    |---|---|---|---|
    | `Step1` | own (AP + captive DNS) | only the Wi-Fi | a sent network: `Trying` |
    | `Trying` | joining, 15 s, no server | "Even verbinden" | joined: `Step2`; not: `Failed` |
    | `Step2` | home | the rest; the code screen, then "Vul de rest in" once the page is open | "Lukt het niet?": `Help`; another Wi-Fi: `Step1` |
    | `Help` | home (the page stays up) | why the phone can't reach it | `Step2`, or `Offline` |
    | `Failed` | off | wrong password or router off | `Step1`, or `Offline` |
    | `Offline` | own | the full form without the Wi-Fi | |

    First-time setup asks the language first, always. A stored network skips `Step1` (`setupStart`), in settings mode too.
  - **What is stored when** (D2): a joined network at once (`settings::saveNetwork`: only those two fields, only when
    they changed, "complete" untouched), so a power cut in step two comes back in step two. Everything else, and
    "complete", at Save; no Wi-Fi check follows a Save, because the network was joined before the page asked for the rest. A
    network that could not be joined stays in RAM and is stored with a Save in `Offline` (`Context::fillNetwork`).
    The time sync starts at the join, so "Klaar!" can show the local time, and with a home town its name (only when
    `place::drawable` finds every letter in the fonts) and today's sun times.
  - **The page's address at home** (D3): `http://<ip>/<code>/`, a fresh 6-character code from `esp_random()` each boot
    (`matchCode`). Anything without it gets an empty 404 and is not activity; the code without its slash is
    redirected (for a typed address). The page uses relative addresses only and sends no referrer.
  - **Endpoints** (D4, `setup/portal`): own network `/`, `/cfg.json`, `/wifi`, `/save`, `/scan`, `/ping`, `/reset` and the
    captive 302 for the rest; home network, below the code, `/`, `/cfg.json`, `/save`, `/rewifi`, `/ping`, `/reset`.
    The home town (real-weather D6, D7) is chosen on the home network only. The **phone** does the search and gets the first
    forecast, both at Open-Meteo and from an empty sandboxed frame, so the service sees neither a referrer nor the page's
    address; the device makes no request in setup mode. `/save` then gets `place` (country, name, region, postcode,
    position) and `fc` (the CSV as received) and trusts neither: `core/place` checks the one, `core/forecast`'s parser the
    other. No `place` field = unchanged, an empty one = removed; a bad place is an error on the field, a bad `fc` is
    dropped. Another town drops the kept forecast.
    The school holidays (school-holidays D4-D6) work the same way: the phone asks OpenHolidays for the regions of the country
    and the holidays of the chosen region, and shows them with their names. `/save` gets `hreg` (country, kind, code) and
    `hols` (the dates), both checked by `core/holidays`. No `hreg` = unchanged, which is what the full form on the own
    network sends; it shows the known dates as text. "Aanpassen" makes a found holiday a typed one (`b0f`..`b5t`).
    `/wifi` (`parseWifi`) is the only one that takes a network, `/save` (`parseForm`) ignores one. `cfg.json` never holds
    the password; at home it also leaves out the network list and whether a password is stored.
  - **Schedule section:** seven rows, Mon..Sun, each a tick (school day) plus a start and an end time; an
    unticked row greys its times out but keeps them. It posts `days` plus `s0..s6` / `e0..e6` (`HH:MM`, index =
    weekday, Sun = 0) only when it was touched (`parseForm` then takes the whole section; an empty or bad time is
    unset). `cfg.json` sends each day's effective start and end as 7-element `"HH:MM"` arrays, so a row never
    opens empty. `setup_rules::schedule` falls back per day: one bad pair never resets the other days.
  - **First-time setup sleeps by itself** (setup-deep-sleep D4): `housekeeping()` asks the core's `setup_rules::setupIdle`
    (`SETUP_DIM_MS` 2 min, `SETUP_SLEEP_MS` 5 min, `-DSETUP_SLEEP_MS=N` overrides) every loop pass, in the language loop
    and the portal loop alike. A touch counts when it starts, not while it is held (`touchRead`), so pressure resting
    on the screen in a box doesn't keep setup awake. Dim at 2 min with no touch or BOOT press (backlight 28; settings mode dims too). Deep
    sleep (`deepSleep("idle")`, §3) 5 min after the later of the last touch or BOOT press and the last time a phone
    was joined: `pollStations()` stamps `s_lastPhone` every 500 ms while `softAPgetStationNum() > 0`. On the home network
    there is no station to count: the page counts as open until `SETUP_PAGE_OPEN_MS` (5 min) after its last request
    (`pageOpenStamp`; the page pings while it is visible). A joined phone
    only defers the sleep: it does not undim the screen and does not feed settings mode's 10 min return. Never while
    busy (a save or a phase change is pending, or a network is being tried); the Failed and Help screens are not busy.
    Settings mode never sleeps by idle; its 10 min return to the pet is unchanged.
  - **BOOT short press = deep sleep now** (D5): `grownups::poll` turns a release before the 3 s hint
    (`BootAct::Sleep`) into `Hooks::sleep`; setup mode's hook calls `deepSleep("boot")` unless busy (`[setup] BOOT: busy,
    no sleep`), in settings mode too (the wake is then a fresh boot into the pet). `poll` does nothing while the settings confirm or the erase screen is open (`grownups::modal()`). It
    runs from `housekeeping()`, between `lv_timer_handler()` passes (the flush is blocking), so the never-returning
    sleep cuts no flush short. The 3 s hint, settings and 10 s erase holds are as before.
  - **The waking press does not re-sleep** (D5): a BOOT wake is a fresh boot with GPIO0 still low. `grownups::begin()`
    calls `grownups::markWakePress()` when it reads low; the press that is down is then flagged `wake`, and its short
    release gives `None` instead of `Sleep` (its 3 s and 10 s holds still work). When BOOT is physically down,
    `markWakePress` starts the hold's press and settles the debouncer itself, so a late first `poll` cannot let the
    150 ms grace (`BOOT_WAKE_GRACE_MS`) run out. A mark with no press is dropped, so it never eats a later short press.

## 12b. The grove's care stars (grove-and-rooms D10, D12, D13; grove-steady-care D1-D7)

- **Counted stars** (`core/grove`, `test_grove`): a star is a count, not a named slot. `GroveState::stars` keeps
  today's count in its upper nibble (`stars >> 4`, 0..15, saturating); the low nibble is only ever the old
  four-star firmware's bits. `earn(g, today)` scores the old day first, starts a later day at 0, then counts one
  (true = a star was added, false only at 15); `score` credits `starsDay` once: over, at least `GOOD_DAY_STARS`
  (6) stars, later than `lastCredited`; `countToday` is what the UI and the log read (0 for an earlier day; an old
  day's count stays in the record until the next earn). `upgradeLegacy` turns old bits into a count (three or
  more old bits become 6, so an open good day is still credited once; fewer keep their number; idempotent).
  `level` / `flowers`. Day 0 is "never". Nothing decrements `goodDays`, so levels never fall.
- **What counts** (`grove::counts`, D2): a meal, drink, play or bath counts when the meter it fills (Hunger,
  Thirst, Fun, Hygiene) was below `LOW_NEED` (60, the HUD's green line, `meter.h` `METER_MID_BELOW`) just before
  the care; a tuck-in counts when it is the first of the night (`!pet.tucked()` before `tuckIn()`) and, while
  the clock is known, `bedStarCounts` (not from the day change to the wake time, 03:00-07:00 by default). A
  green-meter care happens in full, with no star. Snacks, books and medicine earn none.
- **Pacing** (`grove::Pacing`, D3): one star per kind of care (`Care`: meal, drink, play, bath, tuck-in) per hour.
  `paced(p, k, nowMs)` is true within 60 min of that kind's last star (unsigned `millis()` maths, wrap-safe; a
  `used` bit per kind, so ms 0 is a real time); `mark` records a star and is called only after `earn` returned
  true. One per slot in RAM (`s_pacing[CARE_SLOTS]`, beside `s_careCap`): a swap keeps it, a restart starts the
  hour over, the `~8` debug key clears the active animal's. So one hour holds at most five stars (four by day), and
  six always means two visits.
- **One day number** (`grove::dayNow`, fed by `grove_save::today`): the calendar's `groveDay` while the clock is
  known, with the day changing at `dayStart(wakeMin)` (03:00, or the wake time when that is earlier: a tuck-in
  after midnight belongs to the evening, breakfast always starts the new day). The calendar also anchors the
  powered-on counter (day, counter, minutes into the day); with no clock, the anchor day plus whole days of
  powered-on time (rolls over near the day start if the device stayed on), or `noClockDay` before any clock. It
  never returns less than the last day fed (saved), so a boot without network time after calendar days cannot
  fall back to small counter days, and moving the day start from 07:00 to 03:00 only ever moves the day ahead; a
  returning clock resumes the calendar.
- **When it is scored** (active animal only): at boot (every animal logged), the wake transition (`takeWake`), a
  swap (`applySpeciesSwap`, once the new animal is in `pet`), and whenever the fed day changes (checked in the minute tick, which
  also advances the counter, dark gaps included; nothing wakes the device at 03:00, so a dark device scores at the
  next pass). `earn` scores too. A credit sets `pendingReveal` (story 7 plays it).
- **Star hooks** in `main.cpp`, one `careStar(Care, needBefore, firstTuck = false)` (`firstTuck` is `!pet.tucked()` before `tuckIn()`, tuck-in only): the active animal is hatched and the `~9`
  no-star mode is off, then `counts`, then `paced`, then `earn` and `mark`, then the pop, the sparkle and the log
  (`[grove] meal: green (63), no star`, `[grove] play: paced, no star`, ...).

  | Call site | Kind | Need read |
  |---|---|---|
  | FEED, `f` | meal | Hunger before `pet.meal()` |
  | DRINK, `d` | drink | Thirst before |
  | quick play, `p`, the grove's ball kick, a visit, `gameFinish` | play | Fun before |
  | a cuddle session (`creditCuddleSession`) | play | Fun at the session's first beat (`s_cdFun0`) |
  | bath completion | bath | Hygiene before `pet.clean()` |
  | the lamp (`onLamp`), `b` | tuck-in | first tuck tonight, and `bedStarCounts` |

  A new star pops three star particles up from the pet in the current room, before the action's own bursts (the
  pool has 8 slots), and twinkles the newest gold slot when the Grove's bar is shown.
- **The widget** (`ui/stars`): one 224 x 44 custom-draw object in the Grove page's reserved strip, owned by
  `actionbar::setWidget` (shown only with that page and a visible bar). `stars::set(count)` draws six plain stars
  in 37 px slots: the first `min(count, 6)` gold (gold rim and fill), the rest cream with a grey rim; no pictures;
  the sixth carries a flower mark. Each star is five triangles over a disc (an outline star, then the fill). The
  whole strip is one tap target (`TapFn` takes no slot): main's `neededRoom()` through `shortcutTo` (the Bedroom
  at night while not tucked, else the room of the lowest meter below 60, ties in meter order tummy, drink, fun,
  clean; else nothing). Culled per slot; invalidated only when the count changes and for the ~0.9 s twinkle on the
  newest gold slot (slot 5 once full).
- **Unlocks** (`ui/grove`, namespace `grove_view`; D9): four custom-draw objects on the Grove tile, built once by
  `ui::buildScene`. The treehouse (its own trunk, ladder and hut), the pond and the swing come right after the trees
  layer, before the decor, clouds, critters, poop and grass, so the grass sways in front of the swing's legs and a
  poop is never covered. The flowers (one object, up to 8) come right after the grass, behind the pet on the
  overlay. `grove_view::set(goodDays)` shows them by `grove::shows` (flowers 1, pond 3, swing 5, treehouse 8;
  one flower per good day); main calls it once before the scene is built and every loop pass with the active
  animal's `goodDays` (a no-op unless it changed, then it invalidates and logs `[grove] unlocks lvl=L flowers=F`),
  which covers a credit, a swap and the `+` key. Game mode hides them with the trees (`ui::setScenery`).
  Drawn with plain rects, pills and Bresenham lines only (the direct-fill path; the roof is stepped rects, the pond
  a scanline ellipse), each object sized to its own box. Nothing moves at rest: they redraw when the count, the
  biome or the sky changes (the pond's water is the live `SKY_COLOR`, the wood, leaves and petals sink toward
  navy at dusk and night, the hut's window lights up), or for a short reaction (`react` + `tick`: the swing
  sways, the pond ripples, the window lights, a flower wiggles; story 8's taps and the reveal use it).
  `rect(u)` / `flowerRect(i)` / `ballSpot` expose the boxes and the ball's rest spot for story 8.
- **Layout per biome**: `Biome::grove` (`const GroveLayout*`, a trailing field, so initializers that leave it out
  get null = `GROVE_DEFAULT` in `ui/grove.cpp`) holds the treehouse, swing and pond anchors, the ball spot, the 8
  flower slots (in the order they appear), all y relative to `geom.horizonY`, and `GroveDrawFn draw[4]` overrides
  (null = the default drawing; an override draws inside the default box, which is what is culled and
  hit-tested). The default keeps clear of the pet's box (x 85-234), the arrow tabs (x 0-31 / 288-319, y 86-141),
  the poop boxes (x 35-60 / 251-276, y 147-192), the top bar and the action bar (y >= 196). Only the savanna has
  its own (the pond sits lower, in front of the right acacia's foot).
- **The morning reveal** (D13, `revealTick` in `main.cpp`): a credit sets `pendingReveal`; it plays while a finger
  is down on the lit screen (`s_touchDown`, or `s_swallowTouch` for the tap that woke a dark screen; in a
  `DEBUG_KEYS` build also a synthetic tap) with a hatched pet that is awake, home, in Normal mode and not busy
  (after a growing-up party). Level-triggered, so a screen that lit by itself and was never touched shows
  nothing. The banner says "Je tuin groeit! <unlock>" (`grove::newest`: the pond at exactly 3, the swing at 5,
  the treehouse at 8, else the flowers), with no banner burst; six sparks burst at the unlock (the newest flower
  for flowers) and it reacts, at once if the Grove is shown, else once the Grove is really shown (`revealBurstTick`,
  polled: lit, Normal mode, the unlock drawn, so a game's or a dark wake's move through the Grove does not use
  it up; dropped on a swap). The flag is cleared and written at once, so a reboot never replays it. Logged:
  `[grove] reveal <sp> good=G unlock=U (touch|waking tap): banner "...", burst now|when the Grove shows` and
  `[grove] reveal burst U at X,Y`.

- **Taps on the grove** (`grove_view::onTap`, story 8): each drawn unlock is clickable and reports `LV_EVENT_PRESSED`
  (the overlay is not clickable, so a press falls through to it). Hit tests (`LV_OBJ_FLAG_ADV_HITTEST`, needs LVGL's
  private `lv_obj_event_private.h`; without it the whole box counts): the treehouse is its hut (above the trunk's
  top) or the trunk within ±10 px; the flowers count within 8 px of a flower but never inside the pond's box (the
  pond wins on its bank); the pond has an 8 px extended click area; the swing its box. The resting ball
  (`buildBall`) is a 20 x 20 `lv_image` of the species' kick-ball prop (`LV_IMAGE_ALIGN_CONTAIN`) at
  `ballSpot()` with a 12 px extended click area; its source is set on boot and swap only for `CAP_KICK` animals
  (`[grove] ball shown | none for this animal`), and `showBall(want)` shows it when it has one, the scenery is on
  and main wants it (home, no egg, no kick running). `tapPoint(what)` is the unlock's middle (the eyes and the
  pond splash aim there).
- **The day's visitor** (`ui/visitor`, namespace `visitor_view`; fresh-days-and-wardrobe D7, visitors-stay-and-play
  D1-D5): one `lv_image` in the critter layer (after the wandering butterfly, before the poop and grass), built once by
  `ui::buildScene`, hidden by default. Its picture is the kind's icon (`img/ui/visitor_*.png`, about 32 px; the
  side-view critters' second frame is their mirror, the butterfly's its wings up), its path `core/critter` (pure,
  `test_critter`: whole pixels on 100 ms steps from the loop clock; the ground lane x 2-62 with its feet at hz + 16
  for the crawlers and hoppers, the air x 236-318, y 40-85 for the butterfly; clear of the pet's box, the tabs, the
  bars, the hut, the trunk, the swing, the pond, the flowers and the resting ball; a poop may sit in front of it).
  `ui::animateScenery` ticks it (so it moves only with the Grove shown) with the scenery on.
  **It stays all day:** main's `visitorTick` is the gate (`visitorDue`: a visitor day that has not said goodbye; home,
  awake, outside the night window `pet.night()`, visible, no egg or picker). A press is `grove_view::TAP_VISITOR` (its
  own object, and `onPress` gives the visitor a press in its box that the flowers or the ball in front of it took).
  "Met" is only the first tap of the day: `onVisitorTap` sets `FLAG_MET` and commits at once, later taps write nothing
  (the morning dream and the `"today"` record are as before, and a restart keeps the visitor).
  **The moment** rides the grove visit machinery (§13 Visits), as `onPuddleTap` does: with `grovePlayRefusal(true)`
  clear and no visit on, the tap is a quick play (`careStar`, `pet.play()`, `careNote`; no `todayNote`) and
  `pet_view::visit(visitorVisit(kind), reach)` with `play::Visit::Butterfly..Frog` (one `VKey` table per kind on the
  shared hops; its 750-2250 ms play window is that kind's moment) and `GroveVisit::visitor` set. So the one pet writer,
  `visitTick`'s cut-short rules (plus the night window and "the visitor left") and `visitEnded` are the visits' own;
  `visitArrived` bursts hearts at the head and `visitTick` keeps the eyes on `visitor_view::centre`. When the pet can't
  come (a refusal, or a visit already on) the tap is only the visitor's `move` with hearts and the pet's eyes on it.
  **Its half** is pure: `critter::meet` (to its spot by 750 ms, its part until 2250, then a hold) and `critter::rejoin`
  (~600 ms back onto its wander path on the live clock), whole pixels on 100 ms steps. main fills a `critter::Anchor`
  at the tap from the live pet box (`stagePetBox`), `petHeadAnchor` and `petBodyBox` (the rig's body part as drawn:
  on a thin animal much narrower than the box), all plus the visit's reach: no species numbers (invariant 2). The ground
  spots, the ladybug's climb (along the grass, up the body's near side) and its perch (the body's side, or the cheek of
  a head at least 2.5 of its widths wide, never over the face) come from the body and head; every pose stays on screen,
  below the meters' strip (the frog's leap too), above the action bar and clear of the arrow tabs, which are built
  after the twin and draw over it (`test_critter`, every species from the narrowest to the widest look).
  `visitor_view::startMoment` runs on the visit's clock; the visitor rejoins by itself when the pet's back hops start
  (2250 ms), and `endMoment()`, the first thing in `visitEnded`, is the cut-short.
  **The front twin** (`visitor_view::buildFront(overlay)`, built once in main's setup after the kite, before
  `fx::build`): the pet is not in the Grove tile, so the critter-layer image can't draw in front of it, and
  re-parenting at runtime is the tree change invariant 4 rules out. A second `lv_image` (hidden, not clickable, 100 B
  of heap) is the one shown for the moment and its rejoin while the critter-layer image hides; only one of the two is
  ever shown, so the invalidated area stays one small box. `ui::roomChanged` calls `groveShown(false)`, which hides the
  twin at once (the overlay shows in every room) and drops the visitor back to its wander.
  **The goodbye** (D5): `visitorTick` remembers the visitor it showed last pass (`s_visSeen`). When the night window
  starts or the animal's day rolls over while it is on screen in the Grove, `visitorBye` plays `visitor_view::bye` (its
  `move`, then `leave` by the nearest edge) and sets a RAM-only latch (`s_visBye`: animal, scene, day; no save change)
  that keeps it gone that day. `visitTick` runs first and cuts a moment short at night, so the goodbye finds it free;
  for any other reason it stops (away, asleep or dozing, another room in view, a picker) it only hides. `/` is the
  debug goodbye.
  Logged `[grove] press visitor`, `[today] visitor <kind> met (first today)`, `... moment ...`, `... says goodbye
  (night|new day|debug)`, `... gone`.
- **The day's weather** (fresh-days-and-wardrobe D7): `ui::setWeather(today::Weather)` (change-only, `[today] weather
  W`) is the one entry point: `fx::setWeather` (drops, flakes, or leaves with `Motion::Blow`, in place of the season's
  drift; the decor's horizon drifts stay), `ui::setWind` (the grass blades sway at twice their amplitude; their cull
  and invalidation boxes widen with it, the grass band is redrawn once at the switch) and `grove_view::setWet`. The
  puddle / snow pile is one culled custom-draw object in the critter layer (built by `grove_view::buildPuddle` right
  before the visitor), procedural (a blue ellipse with a rim and highlights; a white mound with a blue-grey rim and
  a cool foot so it reads on the winter drifts), at the layout's trailing `puddleX` / `puddleDy` (0 =
  `critter::PUDDLE_X` / `PUDDLE_DY`: x 240-278, y hz + 6 .. hz + 15, right of the pet under the swing's feet;
  `test_critter` checks it; only the fourth poop overlaps it and draws in front). It hides with the scenery; its
  reaction (`reactPuddle`: three ripple rings in 1.5 s, or the pile's top bobbing for 0.9 s) is ticked by
  `grove_view::tick` and invalidates only on a step change. A press is `TAP_PUDDLE` (6 px around it; `onPress`
  gives it a press in its box that a flower's pad took, after the visitor). main's `weatherDue` is the gate (the
  active hatched, named animal's fixed, open day is wet or wind, outside the night window `pet.night()`;
  `today::weatherOf(scene, decor::snowSeason(), decor::dateKnown())`), applied every pass after `visitorTick` (an
  egg: None). `onPuddleTap`: with `grovePlayRefusal(true)` clear, the pond's splash visit (`play::Visit::Pond`, reach
  toward the puddle) as an unlock visit's quick play (`careStar`, `pet.play()`, `careNote`; no `todayNote`), with
  `GroveVisit::puddle` set so `visitArrived` ripples it and bursts drops or flakes (`Motion::Rise`) and the eyes aim
  at it; otherwise it only ripples or puffs.

## 13. Play (play-and-games)

- **One pet hit object** (`ui/pethit`) classifies every touch on the pet through `core/play`'s
  `TravelMeter`: a rub is cuddle beats (hearts, +Fun), a short tap is a hop, and in bath mode a rub fills the
  bath bar.
- **One interaction mode at a time** (`s_mode` in `main.cpp`: Normal, Bath, Bedtime, Catch, Memory, Wardrobe; `setMode`
  exits the old before entering the new). Games freeze the care clock in orchestration (`chargeCare` skips decay
  for `pet` and the herd alike; the tick resets on exit), not in `Pet`.
- **The Games corner's buttons start the games** (there is no play-menu panel): catch, memory and quick play
  (`onCornerButton`). A tucked-in sleeper answers with the sleepy bubble and nothing starts; a sick pet can play.
  `ui/gameshell` is the shared game frame; `ui/catchgame` and `ui/memorygame` are the games. A game records its
  start room and returns there at the end; catch first switches instantly to the Grove (its backdrop is the
  biome's sky and ground, D4b: `autoRoom(GROVE, "catch sky")` inside `modeEnter`, before the first game frame),
  memory covers the scene and stays put. Quick play is the short rotation (butterfly, bubbles, kite where the
  animal has it); it never kicks: the kick (`startPlay(now, PLAY_KICK)`) starts from the grove's resting ball (or the `k` debug key).
- **Play points, books and tricks:** points, counted books, learned tricks and the best catch live in the `"play"`
  blob (`io/play_save` v2, per species slot) and never touch the care blob. No currency: points and books only teach
  tricks. Points teach flip (3) and dance (7); counted books teach wink, bow, peekaboo, wiggle and the big jump (2, 4,
  7, 10, 14; `core/play` `tricksForBooks`). A BOOK tap records one pending read (eligibility sampled before
  `pet.read()` and the nap wake: hatched, home, visible, awake, not already reading); `loop()` judges it when Pet's
  Reading ends (same animal, home, picker closed, visible; `play::bookCounts` with a 20 min per-slot gap kept in RAM,
  so the first book after boot counts). A swap or opening the picker drops it. A counted book sparks at the head and
  announces a newly taught trick (performed only if a trick may start; it stays learned either way).
- **Tricks are a rig overlay, not a pose write:** `play/tricks` held poses → `pet_view::trick` → `PetRig::setMotion`
  (whole-pixel offsets of the pet / head group plus ear tic, tail flick, grin, shut eyes, one-eye wink, star eyes,
  O mouth, tongue; no per-frame scale or
  rotation, which cost ~100 ms/frame). The one transform is the flip's held upside-down pose (`FLIP_UPSIDE_DOWN` in
  `play/tricks.h`). Refused while sick, asleep, eating, hidden, in a game or while the feet are steered.
  Every pose change redraws the pet's box (~50-65 ms under snow), so poses are few and whole-pet steps fewer (a
  native test holds the budget).
- **The grove's ball** (story 8, `onBallTap` in `main.cpp`): a tap on the resting ball, gated like quick play
  (`grovePlayRefusal`: home and hatched, Normal mode, no picker / keypad / party, not eating, playing, cleaning,
  reading or tricking, the Grove shown; asleep answers with the sleepy bubble), runs the kick with quick play's
  accounting: `careStar(CARE_PLAY, fun)`, `pet.play()` (Fun, weight burn), `rewardFor(Play)`, no play point. The kick's
  ball still rolls in from the right (its own choreography); the resting ball hides while it runs. A kick
  cancels a visit (kick > visit).
- **Visits** (`pet_view::visit`, `play::visitPose`, `onGroveTap` / `visitTick` in `main.cpp`): a tap on the pond,
  swing or treehouse while the pet is awake, well, home and idle (the same gate, plus not sick) plays a ~3.1 s
  held-pose overlay in the trick slot (`tricking()` is true): two whole-pixel hops toward the unlock (reach = half
  the way, at most 48 px, 24 for the swing so the seat stays visible, clamped 2 px inside the screen), the play
  (swing: sway; pond: crouch, O mouth, splash sparks; treehouse: look up, wave with ear and tail flicks), and two
  hops back to the identity pose, so the pet ends on its spot. The `POSE_ARRIVE` key is a cue: main makes the
  unlock react (and the pond splash) once. It counts as a quick play (a play star if Fun was below 60, `pet.play()`, no play point) at the
  start. No allocation: the tables are const, the state is a few statics. Refused, the unlock only reacts
  (`[grove] tap <u>: <why>, the <u> only reacts`); flowers always just wiggle. **Interruptions** (one check per
  pass in `visitTick`): left home, a mode starts, the room changes, eating, a play starts, cleaning, asleep, sick,
  a party or hidden cut the visit and the pet snaps home that pass (`cancelVisit`, then `updateGiraffe` +
  `enterIdle`). While visiting the pet's hit object is off, so a tap on the moved pet falls through to whatever
  is under it (an unlock only reacts, as it is busy); a swap, `setVisible(false)` or a trick also clears it.
- **Show-off tricks** (`showOffTick`): in the Grove only, a happy (`shownEmotion() == Happy`), awake (not dozing,
  not dark), idle pet at home that knows at least one trick performs one (`performTrick`) 45-90 s
  (`SHOWOFF_MIN_MS`..`MAX_MS`, random) after the last touch; not while a thought bubble or a speech bubble shows. It
  gives nothing (no Fun, no star) and the timer re-arms on any touch (`s_lastInteract`) and after each show-off;
  when it is due but not allowed it waits. Logged `[play] show-off in the Grove (N s after the last touch)`.
