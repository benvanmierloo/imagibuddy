# Proposal

## Why

After two weeks with a real child, the pet stopped being fun: "nothing changes". Every kind of progress is
over by about day 10. The pet is grown up on day 7, the grove is complete after 8 good-care days, and the
tricks are learned by 14 books and 7 play points. From then on, every day looks the same and there is
nothing to look forward to. This change adds two things: something new every day, and goals that keep
coming after the pet is grown up.

## What Changes

- **A surprise every day.** Each day (the grove's 03:00–03:00 day) brings one scene surprise, picked from
  that day and that animal:
  - a **visitor** in the Grove, a small critter such as a butterfly, ladybug, snail, bird, hedgehog or frog.
    It wanders about, and a tap makes it do its move and the pet react before it leaves;
  - or **weather**: rain with a puddle to jump in, wind that blows leaves and bends the grass, or (in the snow
    season) a snow day with a snow pile to jump in.
- **A morning dream.** At the first touch of the morning, the pet's thought bubble shows what it dreamed.
  That is yesterday's highlight (the visitor it met, or its idea it got to do), or else one of its
  daydreams.
- **Today's idea.** Every day the pet has one idea of something it would like to do, picked only from
  things it can do now: visit the pond, swing or treehouse, read a book, play Catch or Memory, have a bath,
  or get a cuddle. When no need is low, the thought bubble shows the idea, and a tap leads to
  the right room. When the idea comes true, the pet does a happy dance with hearts and a banner. It is never
  a need and it never costs anything; an idea that doesn't happen just goes away at the end of the day.
  Every 7th idea that comes true brings a small present: a new piece to wear (a sun hat, a beanie, bunny
  ears, headphones, a feather, a cherry clip), roughly one a week.
- **Growing up keeps going.** After the grown-up party, a grown-up gets a party at **day 14, 30, 50 and
  100** ("Mochi is 2 weken!", "1 maand", "50 dagen", "100 dagen"), each with a new piece to wear: a flower
  crown, a party hat, a rainbow band and a golden crown. A pet already past a milestone when this ships gets
  one party, with every piece it missed.
- **A wardrobe in the Bedroom.** A new Bedroom button opens the wardrobe. It shows every piece the pet has
  earned (bow, star clip, its style's accessory, milestone pieces, idea pieces), plus "nothing".
- **The other style accessories can be earned too.** A grown-up keeps its own style, but it can earn the
  other three style hats by getting that style's care after it grew up: 30 baths for the tiara, 40 plays
  for the sweatband, 18 books or tuck-ins for the nightcap, 18 snacks for the chef hat (at most 4 of a kind
  an hour). Each has a locked tile with the care's picture and a progress bar, and a present banner when it
  arrives. A tap puts that piece
  on, and the choice is saved per animal. Pieces still to come show as a locked "?" with the day they
  arrive, and the next idea piece shows how many ideas are still to go, so there is always something to
  look forward to. The pet wears one piece at a time.
- Unchanged: the care rules, stars, grove levels, stages, style, tricks and games. Nothing adds a need,
  currency or penalty, and nothing is ever taken away.

## Capabilities

### New Capabilities

- `daily-surprises`: what a surprise day is and how it is picked; the Grove visitor, the weather and its
  puddle or snow pile, the morning dream, today's idea and its happy reaction, the order of the morning
  touch, how it behaves without a clock, and its own save.
- `wardrobe`: the earned pieces (from parties and from ideas), the wardrobe panel in the Bedroom, choosing
  what the pet wears or "nothing", locked pieces still to come, per-animal choice, and its own save.

### Modified Capabilities

- `life-stages`: adds the milestone parties after grown-up (days 14/30/50/100), their pieces and catch-up
  after a gap. "Party gifts" changes: a new gift is put on at its party, and afterwards the pet wears what
  the child chose in the wardrobe instead of always the newest gift.
- `world-rooms`: "Room action bars" changes. The Bedroom bar gains the wardrobe button (bedtime, BOOK,
  wardrobe).
- `visual-feedback`: "Season from the date" changes: on a weather day, the weather replaces the season's
  drift in the Grove for that day. "Asking for a low need" changes: once a day, the morning dream goes
  before a wish. "Happy daydreams" changes: today's idea takes the daydream's turn until it is done.

## Impact

- New pure core `src/core/today.{h,cpp}`: picks the surprise and today's idea, checks whether an idea can
  happen, and picks the dream. `src/core/life.{h,cpp}` gains the milestone rules. Both are covered by `bun
  native` (new `test/test_today`, more `test/test_life`).
- New NVS blobs, one per feature, with `LifeRec` and its `"life"` v1 layout untouched: `"wardrobe"`
  (milestone reached, milestone and idea pieces, ideas come true, the other styles' accessories and their
  counts, worn choice per animal) and `"today"` (the day, idea done, visitor
  met, yesterday's highlight per animal).
- `src/ui/gift.cpp`: ten new procedurally drawn pieces (four milestone, six idea), and drawing at a given anchor (for the wardrobe
  tiles). New `src/ui/wardrobe.{h,cpp}` (panel built on open, deleted on close). New Grove objects created
  at boot: the visitor and the puddle/snow pile. A rain-drop particle kind, and a sideways drift for wind.
- Art: a wardrobe icon, rain drop, idea icons the game doesn't already have, and the visitor icons
  (`img/ui/`, `bun run icons`).
- `src/core/text.{h,cpp}`: milestone, idea-done and idea-present texts (NL/EN).
- `src/main.cpp`: the morning order, the milestone party, the idea checks at each care site, the bubble
  turn, and the new debug keys.
- Docs: `docs/game-logic.md` (new sections), `docs/architecture.md` §5 (the two blobs) and §11,
  `docs/development-guide.md` (debug keys).
