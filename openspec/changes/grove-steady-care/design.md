# Design

## Context

The grove rules live in `src/core/grove.{h,cpp}` and are covered by `test/test_grove`. The design behind them is grove-and-rooms D12 and D13 (`openspec/changes/archive/2026-12-05-grove-and-rooms/design.md`). This change replaces D12's "which events earn stars" and "a grove day runs wake to wake". D13 (the record and the reveal) stands.

- **Stars.** `GroveState` is a frozen 8-byte saved layout, one per slot in the `grove` NVS record (v1, 84 B). Today its `stars` byte holds four star bits in the low nibble (`STAR_MASK`). The upper nibble is always 0 and is masked by `score()` and `starsToday()`.
- **Star hooks.** `main.cpp`'s `earnStar(Star)` is called:
  - after `pet.meal()` (FEED, `f`);
  - before `pet.play()` for quick play (and `p`), the kick, a grove visit and `gameFinish`;
  - after a cuddle session's beats have already added Fun (`creditCuddleSession`);
  - before `pet.clean()` on bath completion;
  - after `pet.tuckIn()` (the lamp, `b`).
- **"Low".** The HUD meter is green from 60, yellow from 30 and red below 30 (`core/meter.h`). Meals and drinks are refused at 80 or more (`FULL_AT`). Play adds 25 Fun, a bath adds 40 Hygiene and removes all poop, and a drink adds 50 Thirst.
- **An existing limiter.** The life system already rate-limits care for style points (`life::CareCap`, 4 per hour per counter, runtime only, one per slot in `s_careCap[CARE_SLOTS]`).
- **The star bar.** `ui/stars` is one custom-draw object in the Grove's bar strip (224 × 44 px, four 56 px slots with pictures). It gets a 4-bit mask through `stars::set`; the simulator calls it too.

## Goals / Non-Goals

**Goals:**
- One plain rule the child can see: a meter that isn't green, fixed, gives a star.
- A good-care day needs care at more than one moment of the day, without any time-of-day rule.
- The saved record keeps its layout and size, and rollback stays safe.

**Non-Goals:**
- No per-kind targets ("two meals and a bath"). Variety comes from the needs draining at their own pace.
- No change to levels, unlocks, the reveal or per-animal records.
- No new settings.

## Decisions

### D1. The count lives in the upper nibble of `stars`
- `stars >> 4` is today's star count, 0..15, saturating.
- The low nibble is only ever non-zero in a record written by the old firmware ("legacy bits").
- `upgradeLegacy(GroveState&)`, run on every slot in `grove_save::begin()`:
  - when the low nibble is non-zero: `n = popcount(low)`; `count = n >= 3 ? GOOD_DAY_STARS : n`; clear the low nibble;
  - otherwise it does nothing, so it is idempotent.
  - when the upper nibble already holds a count (a rollback and re-flash, since older firmware keeps it), the larger of the two is kept, so a count never drops.

  An open day that was good under the old rule stays good and is credited once (by `lastCredited`, as before). A partial day keeps its stars as a count.
- **Rollback:** older firmware masks the upper nibble, so it sees no stars that day. Nothing else changes.

*Alternative: a count in the low nibble.* Rejected. A v1 mask such as `0x6` or `0x8` would read as 6 or 8 stars and credit a day wrongly.

*Alternative: a v2 record.* Rejected. Older firmware would read an unknown version and start every grove fresh on rollback.

### D2. What counts: the meter was not green
The core gets the kinds of care and the rule that decides whether one counts:

```c
enum Care : uint8_t { CARE_MEAL, CARE_DRINK, CARE_PLAY, CARE_BATH, CARE_TUCK, CARE_KINDS };
constexpr uint8_t LOW_NEED = 60;              // = meter::METER_MID_BELOW, the HUD's green line
bool counts(Care k, uint8_t needBefore, bool firstTuckTonight);
```

For meal, drink, play and bath, a care counts when `needBefore < LOW_NEED`. For a tuck-in, it counts when `firstTuckTonight` is true.

One threshold that the child sees on the meter explains every case, including a meal at Hunger 63 that is eaten but earns nothing ("it wasn't really hungry").

It also paces meals and drinks by itself:
- A meal sets Hunger to 100, which takes about 160 minutes of awake time to drop below 60.
- A drink from below 60 lands at 80 or more in most cases, then needs about 54 minutes or more.

*Alternative: count every accepted meal or drink.* Rejected. A drink from 30 lands on 80, is accepted again 3 minutes later at 79, and would earn a second star.

*Alternative: the wish threshold (40).* Rejected. An after-school meal (Hunger about 55) would not count, so school days could not reach six.

**"Need before" at each hook:**
- For play, bath, the kick, visits and `gameFinish`, the hook already runs before the need changes. Read the meter there.
- For a meal, read Hunger before `pet.meal()`. The refusal check already reads it.
- For a cuddle session, read Fun at the session's first beat (`s_cdFun0`, set where `s_cdSession` starts).
- For a tuck-in, the first of the night is `!pet.tucked()` read before `tuckIn()`. `tucked` is saved care state and resets in the morning, so a night-time care wake and re-tuck earns nothing.
- A tuck-in also needs `bedStarCounts(nowMin, dayStartMin, wakeMin)`: false from the day change to the wake time (03:00–07:00 by default), and only checked while the clock is known.

### D3. One star per kind per hour, in RAM, per animal
`struct Pacing { uint32_t lastMs[CARE_KINDS]; uint8_t used; }`, one per slot (`s_pacing[CARE_SLOTS]`, beside `s_careCap`). `paced(p, k, nowMs)` is true when kind `k` earned a star less than 60 minutes ago.

- **Why it is needed:** a very low need takes two plays or two baths (for example Fun 20 → 45 → 70). Without the cap, a neglected pet would pay out double in one sitting.
- **The invariant it buys:** at most five stars in any hour (four by day, since a tuck-in only happens at night), so six always means two visits. It is a native test.
- **Why RAM:** it follows `life::CareCap`. Per slot, so a swap away and back does not reset it. A restart resets it, which is accepted: at worst one extra star after a reboot.
- **What the child sees:** the care happens in full, the pet reacts as usual, and no star pops. The hour cap only matters for very low needs, so the visible rule (D2) explains almost every case.

### D4. The earn entry point
```c
bool earn(GroveState& g, uint16_t today);         // score the old day, start a new one, count++ (saturating 15)
uint8_t countToday(const GroveState& g, uint16_t today);
```

`score()` credits a day with `count >= GOOD_DAY_STARS` (6). Otherwise it is unchanged: the old day is over, it is later than `lastCredited`, and it is credited once.

`main.cpp`'s `careStar(Care k, uint8_t needBefore)` runs in this order:
1. `activeLife` is hatched, and the `~9` no-star mode is off.
2. `counts`, then `paced`.
3. `earn`, then the pop, the sparkle and the log.

The log names the reason when no star comes: `[grove] meal: green (63), no star`, `[grove] play: paced, no star`.

The hook table:

| Call site | Kind | Need read |
|---|---|---|
| FEED, `f` | meal | Hunger before |
| DRINK, `d` | drink | Thirst before (new hook) |
| quick play, `p`, kick, visit, `gameFinish` | play | Fun before |
| cuddle session | play | Fun at the first beat |
| bath completion | bath | Hygiene before |
| lamp, `b` | tuck-in | first tuck tonight, and `bedStarCounts` |

### D5. The grove day changes at 03:00
- `groveDay(localMinutes, dayStartMin)` keeps its maths. Only the argument changes.
- `dayStart(wakeMin)` returns 180, or `wakeMin` when the wake time is earlier.
- `groveToday()` passes `dayStart(s_schedule.wakeMin)`.

**Monotonic.** The 03:00 grove day is never behind the wake-time grove day, so `dayNow` never steps back on the first boot. Between 03:00 and the wake time on flash day the day moves ahead once, and the open day is scored as usual.

**Scoring while dark.** Nothing wakes the device at 03:00. The minute block's `groveToday() != s_groveDay` check scores at the next pass (a dark timer wake, the schedule wake or a touch). `earn` scores the old day before any new star, so no credit is lost.

### D6. The bar: six plain stars, one tap target
- `stars::set(uint8_t count)` draws six 37 px slots across the same 224 px strip.
- The star shrinks from `R_OUT` 21 to 16 (settled in the sim shot: 15 read thin, 16 keeps clear gaps).
- The first `min(count, 6)` stars are gold (gold rim and fill). The rest are cream with a grey rim. There are no pictures.
- The flower mark moves to the sixth slot. The sparkle plays on the newest gold slot (`count - 1`, or slot 5 once full).
- The whole strip is one target. `onStarTap()` without a slot calls `main`'s `neededRoom()`:
  - the Bedroom while `pet.night()` and not tucked;
  - otherwise the room of the lowest meter below 60, with ties in the meter order (tummy, drink, fun, clean);
  - otherwise nothing.

  It goes through `shortcutTo`, which already does nothing while navigation rests.
- The `icon_star_*_14` entries leave `tools/ui_icons.py` (`bun run icons` regenerates `src/ui/icons.{c,h}`). That frees a little flash.

### D7. A debug key for the pacing
`~8` clears the active animal's `Pacing` (RAM), logged as `[grove] DEBUG pacing cleared`. The `F` key moves world time, not real time, so without this a device check would wait a real hour. It is documented beside `~9`.

## Risks / Trade-offs

- **A school day is the tight case.** Breakfast after about 07:45 leaves Hunger above 60 at 15:30, so the after-school meal may not count until later. → About 8–10 stars are available on a school day (morning: meal and drink; after school: drink, play, bath, maybe meal; evening: drink or meal, play, tuck-in), against 6 needed. The maintainer's device week (task 3.4) checks this. If it is short, the knob is `GOOD_DAY_STARS`. It is one constant, so no spec rewrite is needed.
- **The child may wonder "why no star?"** → The green meter explains it in nearly every case. The hour cap is the only invisible part, and it only bites when a need is very low. The pet's own happy reaction still plays.
- **An evening alone can reach six** (after-school care, then the evening, and the tuck-in). → Accepted. That spans several visits over hours, not one burst.
- **A restart resets the hour cap.** → At worst one extra star. Accepted, as for `CareCap`.

## Migration Plan

- Flash as usual. At load, a v1 record's old star bits are converted to a count (D1). A day already good under the old rule is still credited once.
- Rollback: older firmware ignores the count (no stars shown for the open day) and keeps every grove's good days and level.
