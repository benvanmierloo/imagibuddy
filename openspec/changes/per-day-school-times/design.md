# Design

## Context

- **The schedule.** `care::Schedule` (core, hardware-free) has one `schoolStartMin`/`schoolEndMin` pair plus the `schoolDays` weekday mask (Sun = bit 0). Every school question goes through `care::inSchool` (the live flag in main, `catchUpWorldMs`) or `care::nextEdgeUtc` (the dark device's timer wake, power-saving D7). Nothing else reads the times. The only other readers of the fields are the portal's `cfg.json`, main's `SCHEDULE_FROM_BUILD` override and the `[care]` boot log.
- **The stored values.** `setup_rules::SetupValues` is the stored form of the setup page. It is written as the body of the NVS blob `"setup"/"cfg"` (`io/settings`, `MAGIC 0x53`, `VERSION 1`, static-asserted at 284 B). `settings::begin()` ignores any blob whose length or version does not match. That would send a child's set-up device into first-time setup, losing Wi-Fi, name, birthday and holidays. So the layout change needs a real migration, not just a version bump.
- **The setup page.** `portal.html` (gzipped into `portal_html.h` by `tools/gen_portal.py` at build time) sends `days`, `start`, `end` only when the schedule section was touched (`schedDirty`). `parseForm` then takes the whole section at once. `portal.cpp` lists every accepted form key in `KEYS[]` and builds `cfg.json` by hand (`reserve(1024)`).

## Goals / Non-Goals

**Goals:**
- One school window per weekday, owned by the hardware-free core and covered by `bun native`.
- A set-up device updates without losing anything (the v1 blob is read and converted).
- The page stays simple on a phone: seven rows, a tick box and two time inputs each.

**Non-Goals:**
- More than one window per day (for example a lunch break at home).
- Per-date exceptions beyond the existing holiday ranges.
- A Belgian Wednesday half day in the compiled defaults. Without settings, behaviour stays identical (see Decisions, D5).
- Per-day `CARE_SCHOOL_*` build macros.

## Decisions

**D1: Per-weekday arrays next to the existing mask.** `care::Schedule` gets `uint16_t schoolStartMin[7], schoolEndMin[7]` indexed by `wday` (Sun = 0, the `struct tm` convention already used for `schoolDays`). The mask stays the single answer to "is this a school day". A day with its bit clear ignores its times.
- *Alternative:* drop the mask and treat an empty window (start == end) as "no school". Rejected: it changes the page's meaning of a tick box, makes an unticked day lose its times, and changes the stored mask the v1 conversion would carry.

**D2: Core lookups use that day's window.**
- `inSchool(s, ymd, wday, minute)` compares against `[wday]`.
- `nextEdgeUtc` checks each candidate day for its own non-empty window (`end > start`) before adding its start and end. The global `hasSchool` test goes away.
- `catchUpWorldMs` needs no change: it calls `inSchool` per minute with the right `wday`.
- `defaultSchedule()` fills all seven days from `CARE_SCHOOL_START_MIN`/`CARE_SCHOOL_END_MIN`, so `-D` overrides and `SCHEDULE_FROM_BUILD` keep working unchanged.

**D3: Stored values v2 and a pure v1 conversion.**
- `SetupValues` replaces the two scalars with `schoolStartMin[7], schoolEndMin[7]` (UNSET_MIN per entry). The blob grows by 24 B to 308 B. `VERSION` becomes 2, with a new static assert.
- The exact old layout is frozen in `setup_rules` as `SetupValuesV1`, with `static_assert(sizeof == 280)` so it can never drift. A pure `setup_rules::upgradeV1(const SetupValuesV1&) -> SetupValues` copies every field and puts the single start/end (UNSET stays UNSET) into all seven days. Both live in the core so `bun native` tests the conversion.
- `settings::begin()` accepts either a v2 blob of the v2 size or a v1 blob of 284 B. A v1 blob is converted into the in-RAM v2 blob, keeping its flags (complete, holiday, seeded).
- **No write at boot.** The blob is next written when it would be anyway (setup mode's save or a flag change), and that writes v2.

**D4: Per-day fallback in `setup_rules::schedule()`.** For each `wday`, it takes the stored pair when both are set and `start < end <= 1440`. Otherwise both fall back to the compiled pair for that day. This mirrors today's pair check, one day at a time, so one bad day cannot reset the others.

**D5: Compiled defaults stay Mon–Fri 08:30–15:30 on every day.**
- With no settings, behaviour must stay identical (`device-setup`, "Settings override the compiled defaults"). Belgian Wednesday end times also vary by school (11:40, 12:00, 12:05…), so no compiled guess is reliably right.
- The family sets its own Wednesday on the page. Wednesday stays a school day: only its end time changes.

**D6: Page and wire format.**
- **Form:** the schedule section posts `days` (the mask, as now) plus `s0..s6` and `e0..e6` (`HH:MM`, indexed by `wday`). The old `start`/`end` keys go.
- `parseForm` keeps its rule "the section was sent: take all of it". An empty or unparseable time becomes UNSET for that day, which D4 turns into the default.
- **`cfg.json`:** `"start"` and `"end"` become 7-element arrays of `"HH:MM"` (indexed by `wday`) from the effective schedule, so every row opens with real times. That adds about 100 B. With a full Wi-Fi scan list the JSON already reached about 1.4 KB, so the `String` reserve goes from 1024 B to 1536 B to avoid a realloc. Setup mode has the heap to itself (about 75 KB free, 17 KB largest block), so the short-lived 1.5 KB is no concern.
- **Rows:** `portal.html` builds seven rows in Mon..Sun order (the existing `DAYBIT` map): a tick box with the day name and two `type="time"` inputs.
  - An unticked row disables its inputs (greyed out) but keeps their values. Ticking a day brings its times back.
  - Any change sets `schedDirty`, as today.
  - A time edited on one row does not copy to other rows. Seven explicit rows are clearer to a grown-up than a "copy to all" control, and the defaults already fill every row.

## Risks / Trade-offs

- **[A downgrade loses the settings]** Older firmware ignores a v2 blob and opens first-time setup. → This is acceptable for a dev-flashed device. The maintainer reflashes forward, and a re-setup takes a minute. Noted in `docs/architecture.md`.
- **[A v1 conversion bug would wipe a real child's device]** → The conversion is pure and native-tested with a byte-exact v1 fixture (`sizeof == 280`, the field offsets). The serial log prints `settings: v1 upgraded` at boot. The device check covers updating a v1-saved board before any save.
- **[Seven rows are long on a small phone]** → They sit in the collapsed optional section. Each row is one line: tick box, short day name, two time inputs.
- **[`nextEdgeUtc` on a day with an empty window]** A ticked day whose stored pair fell back can never be empty, because the defaults are valid. Only a `-D` build with start == end gives an empty window, and that day then has no edge, as today. → A native test covers a mixed week.

## Migration Plan

1. Flash the new firmware onto a v1-set-up board.
2. On boot, the v1 blob is converted in RAM, and the serial log shows `settings: v1 upgraded`. The device goes straight to the pet.
3. The first save in Settings (or a flag change) writes v2.

Rollback means flashing the old firmware, which needs a new setup (see Risks).
