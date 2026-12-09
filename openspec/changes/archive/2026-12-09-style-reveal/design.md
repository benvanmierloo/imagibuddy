# Design

## Context

- `startParty` (`src/main.cpp`) builds one banner from `GrewKid/GrewTeen/GrewAdult` and calls `fx::banner`.
  `tickParty` makes the size change at 500 ms and pops the gift on at 1200 ms, then commits the record.
  The style itself is already settled earlier, by `life::refresh` when the stage becomes Grown, so
  `r.style` is known when the party starts.
- `fx::banner` queues up to 3 banners (`Q_N`), each cut to 48 bytes (`TEXT_MAX`), and plays them one after
  another (enter, hold ~1.7 s, exit).
- `lifeBehaviourTick` runs the favourite flourish only for a grown-up (`r.style`), on a single timer
  `s_nextFlourish` with `FLOURISH_EVERY_MS` (4 min; 30 s under `LIFE_DEMO`). Debug key `r` forces a style.
- `life::decideStyle(counters)` is pure and already tested. Counters keep counting through the teen days
  and freeze at grown-up.

## Goals / Non-Goals

**Goals:** the rule of which style a pet hints at, and how often, lives in the hardware-free core and is
covered by `bun native`. `main.cpp` only wires it in.

**Non-Goals:** no change to the counters, weights, tie order, settling moment, gifts or save layout; no new
art, effect or sound; no hint for babies and kids.

## Decisions

- **D1: the style banner is a second queued banner, not a longer first one.** `startParty` queues
  `GrewAdult` and then the style line. The gift pops on at 1200 ms while the first banner is still up, so the
  child sees "Bao is nu volwassen!", then the hat, then "Bao houdt van snoepjes!", which links the hat to
  the reason. One combined banner would not fit in 48 bytes with an 8-letter accented name, and it would read
  as one long sentence. The party starts only when nothing else is going on, so the queue (3) has room for 2.
- **D2: the text names the main cause, not every cause.** Sleepyhead counts reading and an on-time tuck-in,
  but reading can count up to 4 times an hour and tuck-in once a night, so "verhaaltjes" (stories) is the
  honest main cause, and it fits the byte limit. Sparkly says "in bad gaan" (bath time), which matches
  "clean". The longest line with a 16-byte name is about 41 bytes, under `TEXT_MAX`. A test enforces this.
- **D3: one core helper picks the flourish style; one gives the interval.**
  `life::flourishStyle(const LifeRec&)` returns `r.style` for a hatched grown-up,
  `decideStyle(r.counters)` for a hatched teen, and `Style::None` otherwise.
  `life::flourishEveryMin(Stage)` returns 4 for Grown, 8 for Teen and 0 otherwise. `main.cpp` keeps
  `LIFE_DEMO` scaling (divide by 8: 30 s / 60 s). The alternative of inlining a teen branch in
  `lifeBehaviourTick` would leave the hint rule untested.
- **D4: the leader is computed at the moment of the flourish, not cached.** `decideStyle` is four
  multiplications, run at most once every few minutes. Computing it live means "the hint follows the care"
  holds with no extra state or save field.
- **D5: one timer for both stages.** `s_nextFlourish` is rescheduled with the interval of the current
  stage. When a teen's party turns it into a grown-up, the next flourish may come up to 8 minutes later
  instead of 4. That is harmless and not worth a reset.

## Risks / Trade-offs

- [A pet with no counted care settles as sparkly and is told it "loves bath time"] → accepted. As a teen it
  already hinted with sparkles, so the line matches what the child saw. A separate "no care" line would be
  new text for a case a caring child won't reach.
- [The teen hint is too rare to be noticed in two days] → about every 8 minutes of content, awake time at
  home is a few dozen times per teen day. On-device check with `LIFE_DEMO`. The interval is one constant.
- [The second banner is dropped if the queue is full] → the party runs only on a quiet home screen.
  `[fx] banner queue full` in the serial log would show it, and the on-device check watches for it.
