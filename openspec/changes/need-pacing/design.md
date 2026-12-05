# Design

## Context

See proposal.md for why. This is how the code stands on `main` (2026-12-05).

**Decay** (`src/pet.*`)
- Hunger, Thirst and Fun share one accumulator, `accum_`, and one interval, `DECAY_INTERVAL_MS = 288000` (4.8 min).
- `decayInterval()` applies the stage factor `rateQ8_` (baby 384, kid 320, else 256).
- `update()` and `catchUp()` both walk that one interval. `catchUp()` floors each need at `CATCHUP_FLOOR = 25`.
- Hygiene is skipped; it only drops per poop tick (`POOP_INTERVAL_MS`, `POOP_SPAWN_PENALTY`).
- `accum_` is not part of `CareState`, so it is not saved.

**Care actions**
- `meal()`, `drink()` and `snack()` return `void`. They are no-ops unless `presence() == Home`, and call `careHook()`, which starts the Excited window, wakes a night/stage-napping pet and counts toward recovery.
- `DRINK_AMOUNT = 25`.
- In `main.cpp`, `onButton` runs `wakeFromStageNap("care"); pet.meal(); startEat(...); rewardFor(...)` (FEED, ~line 2300). DRINK and the context snack (`Ctx::Snack`, ~line 1442) follow the same shape. Debug keys `f`, `x` and the drink key call the same methods.

**Night edge**
- `Pet::setNight()`: the first call after boot only sets the level. Later calls are edges; the wake branch arms the grumpy morning.
- `main` feeds it from `care::inNight` once the clock is synced (`feedNight`).
- Boot catch-up (`runCatchUp`) runs `care::catchUpWorldMs(schedule, lastSeenUtc, nowUtc, tz)` then `pet.catchUp()`. It is skipped when the clock is unknown or the pet is at grandma's.

**Meters** (`src/ui/hud.cpp`)
- Each meter is a 10 px icon plus 4 × 8 px heart images (`icon_heart_full/empty`), 46 px wide, from x 112 in a bar whose visible height is 26 px.
- `setNeeds(v, lowThreshold)` swaps heart images only when `heartsFor()` changes. `tick()` hops the icon of a low need.
- The night chrome restyles the bar navy.
- `heartsFor` lives in `src/core/hearts.h`, tested by `test/test_hearts`.

**Action bar** (`src/ui/actionbar.*`)
- Each button is a transparent hit container holding a 36 px circle with an image child.
- The pressed state is a theme style (`translate_y 2` plus darker bg). Latched is `LV_STATE_CHECKED` (white ring).

**Constraints** (architecture §6)
- Objects are created once at boot.
- No opacity or transform styles on widgets with children.
- Every invalidated area costs a full scene pass, so movers must change in coarse steps.
- `fx::say(icon, text)` clips text to 18 characters.

## Goals / Non-Goals

**Goals:**
- Per-need rates live in the hardware-free core and are covered by `bun native`.
- Refusal and morning appetite are core rules, so the debug keys, the sim and the buttons all behave alike.
- The rest timers and the meter maths are pure helpers, so they can be unit-tested.

**Non-Goals:**
- No new rig animation for refusal (no head shake). The speech bubble carries it.
- No change to Fun, Hygiene, poop, sickness timers, catch-up cap or floor, stage factors or the style counters.
- No save format change.
- The `wish()` and emotion thresholds stay as they are (wish < 40, low < 30, sad < 15).

## Decisions

**D1. One accumulator and interval per decaying need.**
- `Pet` gets `DECAY_MS[STAT_COUNT] = {240000, 162000, 288000, 0}`: Hunger 4.0 min, Thirst 2.7 min, Fun 4.8 min, Hygiene none. It also gets `accum_[3]`.
- `decayInterval(i)` applies `rateQ8_` per need.
- `update()` loops each need over its own accumulator. `catchUp()` computes steps per need and keeps `floorSub`.
- `DECAY_INTERVAL_MS` is removed; the tests use the per-need constants.
- *Alternative:* keep one accumulator and lower different amounts per step. Rejected: the ratios (4.0 : 2.7 : 4.8) aren't whole numbers, so steps would be uneven and the "1 point per interval" spec would not hold.
- **Why it is safe:** the accumulators are runtime-only, as `accum_` was, so old saves load unchanged.

**D2. Refusal lives in `Pet`.**
- `Pet::FULL_AT = 80`. `refusesFood()` is `hunger() >= FULL_AT`; `refusesDrink()` is `thirst() >= FULL_AT`. `refusesSnack()` is `hunger() >= 100`: a treat fits until the tummy is completely full (decided on the device). All only matter at home.
- `meal()`, `snack()` and `drink()` return `bool` (true = taken). When refused they return false and do nothing, so there is no `careHook()`: no wake, no recovery count, no Excited.
- `main` checks the predicate *before* `wakeFromStageNap`, `careNote`, the eat or drink animation, the reward and the rest. On refusal it calls `fx::say(icon_need_hunger_16 | icon_need_thirst_16, tr(...))` and returns.
- New `TextId`s, both within 18 characters:
  - `SayFull`: "Ik zit vol!" / "I'm full!"
  - `SayNotThirsty`: "Ik heb geen dorst!" / "I'm not thirsty!"
- *Alternative:* refuse only in `main`. Rejected: the debug keys and future callers would bypass it, and it could not be unit-tested.

**D3. Morning appetite: a `Pet` rule fired by two triggers.**
- `Pet::morningAppetite()` lowers Hunger to `MORNING_HUNGER = 25` and Thirst to `MORNING_THIRST = 30` when higher. It is a no-op at grandma's (school still counts). It is not a care action.
- **Why Thirst 30 (decided on the device):** with both at 25, Thirst (the faster need) dropped below Hunger within ~2 min of waking, so the face and the wish turned to drink before breakfast. Starting 5 higher keeps the pet hungry with a food wish for ~40 min (a teen; ~33 a kid), and Thirst is below 30 by breakfast, so the thirsty face follows the meal.
- **Wake edge:** `setNight()`'s day branch, a real edge and not the first call after boot, latches `wokeUp_`. `main` reads `pet.takeWake()` each loop and, if the animal is hatched, calls `morningAppetite()`. This also covers the dark device: the power-saving timer wake lands on the wake edge.
- **Boot:** a new pure `care::wakeBetween(schedule, lastSeenUtc, nowUtc, tz)` says whether a wake time lies in `(lastSeen, now]`. `runCatchUp` calls it after `pet.catchUp()` and applies `morningAppetite()` when true and hatched. The clock-unknown and grandma early-returns skip it, as the spec says.
- No double application: the first `setNight()` after boot is level-only, and the rule is idempotent (min) anyway.
- *Alternative:* let Hunger and Thirst decay at night at a reduced rate. Rejected: it breaks "night pauses the world", the spec the power and sickness rules rely on.

**D4. Rests are pure timers in `core`, owned by `main`.**
- `src/core/rest.h`: `struct Rest { uint32_t startMs, lenMs; }` with `start(now, len)`, `ready(now)` (wrap-safe, `lenMs == 0` = ready) and `progress(now, steps)` (0..steps, rounded down).
- `FEED_REST_MS = 300000` (FEED only) and `DRINK_REST_MS = 180000`. The snack never rests (decided on the device: a grey snack button after a meal was confusing, and the refusal at 100 is limit enough).
- A rest starts only after an action was taken, never on a refusal or a no-op (away).
- `millis()` keeps running through the dark device's light sleep, so a rest is real time. Rests are not saved, as the spec says.
- **The button gate in `onButton`:** if the rest is not ready, call `actionbar::nudge(id)` and return. Only FEED and DRINK have a rest (and a ring).

**D5. Rest visuals in `actionbar`.**
- Per button, create once at boot an `lv_arc` (42 px, 3 px wide, theme ink at low contrast on the track, a saturated sibling of the button's candy colour on the indicator: `theme::ringFor`, green / blue) as a child of the hit container, centred on the circle. It starts hidden.
- `actionbar::setRest(id, uint8_t step)`, with `step` from 0 to `REST_STEPS = 24`. While `step < 24`:
  - the arc shows with angle `step × 15°`;
  - the button is greyed out: the circle's bg and rim switch to the theme greys (`REST_GREY`, `REST_GREY_RIM`; plain colours, no opacity);
  - the icon image is recoloured 80% toward `REST_GREY_ICON` (`image_recolor_opa`). Allowed by invariant 12: the image has no children.
  - *Why grey, not faded (decided on the device):* a candy-to-cream fade did not read as "not available"; a grey button with the timer ring in colour does.
- At 24 the arc hides and the styles reset. `setRest` only touches LVGL when the step changes, so a 5 min rest invalidates the arc ~24 times (every 12.5 s) and a 3 min rest every 7.5 s.
- `actionbar::nudge(id)`: a 300 ms left-right wiggle of the circle via `translate_x` (−2, +2, −2, 0) in whole pixels, driven by `actionbar::tick(now)` from the loop clock. No `lv_anim`, as invariant 12 requires.
- *Alternatives:*
  - A fill rising inside the circle: needs clipping the circle's children, which is a layered draw. Rejected by the heap rules.
  - A text countdown: unreadable at 36 px.

**D6. Bar meters in `hud`.**
- `src/core/meter.h` (replaces `hearts.h`, header-only, native-tested):
  - `meterFillPx(v, width)`: 0 for 0; otherwise `max(MIN_STUB, round(v × width / 100))`, clamped to width.
  - `meterLevel(v)`: `Low` < 30, `Mid` < 60, else `Ok`. The threshold 30 is the pet's `LOW_THRESHOLD`, passed in.
- **Layout:** each meter is a 12 px icon, a 2 px gap and a 30 × 8 px bar (track plus fill, both `lv_obj` with radius 4, no children). 46 px wide, the same as today, so the top-bar layout and name truncation do not change.
- New 12 px need icons (`need_*_12` in `tools/ui_icons.py`, then `bun run icons`). `heart_full` and `heart_empty` leave the icon list; particle hearts (`p_heart`) stay.
- **Theme:**
  - `METER_OK`: candy green, close to mint-deep but lighter, ~`0x3cbe6e`.
  - `METER_MID`: `SUN`.
  - `METER_LOW`: a clear red, ~`0xf0505a`.
  - Tracks: `0xd6dce8` by day and `NAVY_ACCENT` by night. The night chrome restyles the tracks with the bar.
- `setNeeds` sets the fill width and colour only when the pixel width or level changes. Hunger at 1 point per 4 min moves the bar 1 px about every 13 min.
- **Why red for low:** the maintainer compared red and the theme's bubblegum pink in mockups and chose red. Pink is the old filled-heart colour, which meant "full", and red reads most clearly as "low" on the small screen. This reverses the earlier "no alarming colour" rule on purpose. The red joins the theme as a meter colour, so the palette rule still holds.

**D7. The numbers, for reference** (teen or grown-up; a weekend is 13 world-h awake, a school day ~7.75)

| | Interval | Empty | Wish < 40 after a refill | Refill |
|---|---|---|---|---|
| Hunger | 4.0 min | 6 h 40 | ~4 h after a meal | meal → 100, refused ≥ 80 |
| Thirst | 2.7 min | 4 h 30 | ~2 h 15 after a drink from 40 | +50, refused ≥ 80 |
| Fun | 4.8 min | 8 h | unchanged | +25 |

- A baby runs ×1.5 (Hunger empty in ~4 h 27), a kid ×1.25.
- Sick after Hunger has been 0 for 2 h, so ~8 h 40 without food from full.

## Risks / Trade-offs

- [Skipping breakfast gets the pet sick by mid-morning: from the 25 it wakes with, Hunger hits 0 after ~1 h 40 (a baby ~1 h 07), then 2 h more before sickness, so ~10:40 for a teen and ~10:10 for a baby on a home day.] → This is the intended "breakfast matters", and the hungry face and food wish show from 07:00. Sickness is kind (medicine or two care actions cure it). On a school day the world runs at ¼ speed, so it takes much longer. If it feels harsh on the device, raise `MORNING_HUNGER` (e.g. 30, still below the wish line; keep Thirst 5 above it). The spec's scenarios name 25, so that change goes through the spec.
- [The baby may feel needy: a hunger wish ~2 h 40 after a meal.] → Babies also nap 20 of every 90 min, and the baby stage is days 1–2 only. Watch it on the device; the knob is `needRateQ8(Baby)`, not this change's rates.
- [The refusal and rest gates could block a needed action.] → The refusal line is 80, so a need in the wish (< 40) or low (< 30) zones is never refused. Rests are short and never apply to medicine, the house, clean, play or tuck-in.
- [Recovering through care actions gets slower: two meals in a row no longer works (the second is refused), and two drinks need Thirst below 30 at the start plus a 3-minute rest between them.] → Medicine still cures at once, and mixed care (meal + clean, drink + play) still counts. This fits the intent: care, not mashing, cures.
- [Morning appetite at a boot during school hours, after the device was off overnight.] → It applies: the pet woke that morning, at school or not. Only grandma's is exempt; there the world is paused.
- [More top-bar invalidations.] → The bars change only on whole-pixel steps (minutes apart). The arcs change in 24 coarse steps. Both are far below the cost the sleep-Z grouping fixed.
- [`setNight` edge versus the debug keys `D`/`N`.] → A forced day is an edge, so it also applies morning appetite. That is useful for testing and harmless.

## Migration Plan

- No save migration. A device updated mid-day keeps its needs. The new rates apply from the next tick, and the first morning appetite comes at the next wake time.
- Rollback is a plain reflash of the previous firmware; nothing new is persisted.

## Open Questions

- Exact candy green for `METER_OK`, the exact red for `METER_LOW` and the night track tone: settle on the device by looking at it. Neither changes the spec or the tasks.
