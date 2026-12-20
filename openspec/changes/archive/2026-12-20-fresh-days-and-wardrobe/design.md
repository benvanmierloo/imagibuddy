# Design

## Context

- **Life and gifts.** `life::LifeRec` is a saved 40 B layout (`"life"` v1, `static_assert`). Its `gifts` byte
  uses 6 of 8 bits, one per accessory. `life::wornGift` always picks the highest bit. `ui/gift.cpp` is one
  custom-draw object at `petHeadAnchor` that draws the six pieces procedurally in head units (32 = the
  head's half-width). The party (`startParty` / `tickParty` in `main.cpp`) waits for `s_mode == Normal`,
  home, awake, idle and a touch. It pops the gift on at 1200 ms and commits the record there, so a power cut
  replays it. `life::currentDay` is the calendar day, else `1 + awakeMin/1440`, and `awakeMin` (uint16)
  stops at 65535 minutes, so without a clock the day stops at 46.
- **The grove day.** `grove::dayNow(DayClock&, …)` gives a uint16 day number (03:00–03:00) that never steps
  back. It keeps counting from powered-on minutes when there is no clock. The grove reveal (`revealTick`)
  runs right after the party gate in `loop()`.
- **The thought bubble.** `bubbleTick` owns one bubble. A need wish (below 40) comes first. A daydream
  (species `dreams[]`, 64 px) shows only when the pet is Happy and it is the dream's turn. The low-battery
  plug shares the bubble. A tapped wish goes to its room (`world-rooms`).
- **Grove play.** Taps on the pond, swing and treehouse start `pet_view::visit(kind, reach)` (the trick
  overlay), counted as a quick play. `grove_view::react` animates an unlock the pet can't visit.
  `GroveLayout` holds per-biome spots, and its trailing fields are zero when a biome leaves them out.
- **Effects.** `fx` has 8 particle slots. The season's ambient drift (`setAmbient`, at most 6 live) holds one
  kind plus a motion and is held while the Grove is not shown (`pauseAmbient`). The banner queue holds
  3; a fourth is dropped.
- **Constraints.** Heap is tight (architecture §6: create at boot, then show, hide and move; no `lv_anim`;
  one object per group of movers; whole-pixel moves). Rules live in the hardware-free core with `bun
  native`. NL first, all text through `tr()`. No coins, no penalties, no death. Every animal's world is
  its own (invariant 9).

## Goals / Non-Goals

**Goals:** every day looks a little different; a grown-up always has a next party and a next piece ahead of
it; the child decides what the pet wears. The pet the child has now keeps its name, stage, style and gifts.

**Non-Goals:** no change to needs, stars, grove levels, stages, style, tricks or games; no collection book or
keepsake shelf (the child skipped the sticker book earlier); no second pet on screen; no sound; no new
milestones after day 100 in this change (see Open Questions).

## Decisions

### D1: Two new blobs, `LifeRec` untouched

The child's two-week-old pet has to come through the update whole. Widening `LifeRec` would mean a `"life"`
v2 and a migration of the one record that matters most. Its 2 tail bytes are padding, not fields: they are
zero only because `freshLife` and `clear` memset the record, and nothing guarantees that. Each new
feature instead gets its own NVS blob (invariant 13: one versioned blob per feature, none reads another's
blob; `main` combines them in RAM):

| Key | Magic, version | Per slot (8 slots) |
|---|---|---|
| `"wardrobe"` | `0x57`, v1 | `milestone` (uint8: highest celebrated, 0 = none, 1..4 = day 14/30/50/100), `msPieces` (uint8: the four milestone pieces), `ideasDone` (uint16: ideas come true, saturating), `styleGifts` (uint8: the other styles' accessories earned, the same four bits as `GIFT_TIARA..GIFT_CHEF` shifted down), `styleCount[4]` (uint8: grown-up care toward each, saturating at its need), `worn` (uint8: 0 = auto = newest gift, as before; 1..16 = a `Piece`; 0xFF = nothing) |
| `"today"` | `0x54`, v1 | `day` (uint16 grove day these flags belong to), `scene` and `idea` (uint8, fixed at the day's first look), `recent[3]` (uint8: the last three seen days' scenes, newest first), `flags` (uint8: visitor met, idea done, dream told), `prevDay` (uint16) and `prevHighlight` (uint8) for the morning dream |

Missing or unknown data → fresh (all zero, which means "as before": no milestone, auto worn, nothing done
today). Writes are throttled like the life record: immediately at a party commit, a wardrobe choice, an idea present, a met
visitor, a done idea or a told dream (rare events), and otherwise not at all.

*Alternative:* the 2 padding bytes in v1 with `sanitize` clamping them. Rejected: not guaranteed zero, and
2 bytes don't hold three fields.

### D2: One `Piece` list in the core, and the worn piece as a pure rule

`life::Piece { None, Bow, Star, Tiara, Sweatband, Nightcap, Chef, FlowerCrown, PartyHat, RainbowBand,
GoldCrown, SunHat, Beanie, BunnyEars, Headphones, Feather, CherryClip }`. Idea pieces need no bits of their
own: `life::ideaPieces(ideasDone) = min(ideasDone / 7, 6)` of them, in that order. `life::piecesOwned(gifts,
msPieces, ideasDone)` makes one list out of the existing gift bits, the milestone bits and the idea count.
`life::wornPiece(…, worn)` gives: `worn == 0` → the gift bits' newest, then milestone pieces in day order,
the newest winning. This matches today's `wornGift` for existing saves. Idea pieces and the other styles' accessories (`styleGifts`) never win auto: a present sets `worn` to its piece
instead; `0xFF` → None; otherwise that piece if owned, else back to auto. `ui/gift` takes a
`Piece` instead of a gift bit. Its draw code is split into `drawPiece(dc, piece, ax, ay, hw)`, so the
wardrobe tiles draw the same shapes.

### D3: Milestones reuse the party

`life::milestoneFor(day)` → 0..4 for days <14, 14–29, 30–49, 50–99, 100+. Pending =
hatched && `celebrated == Grown` && `milestoneFor(currentDay) > wardrobe.milestone`. A growing-up party
therefore always goes first. The milestone party then waits for the next touch, because the stage party
commits on that touch. `s_party` gets a `kind` (Stage / Milestone). A milestone party skips the size tween,
shows "%s is 2 weken!" etc. with confetti, and at the pop commits `milestone = target` and adds every
piece in (old, target]. **Every** party commit (stage or milestone) and every idea present sets `worn` to the
piece it just gave (`life::newestGiven`), so a kid that chose "nothing" still gets its star clip on at the
teen party (`wardrobe`: "a new piece goes on at its party"). A teen party is the one case `worn` = auto
would get wrong. The milestone party also waits for `!fx::bannerBusy()` (new, added in this story): a
grown-up party (two banners), a milestone and a reveal on quick taps would otherwise make four, and the
queue would drop the reveal. `milestone` only ever rises. Days 50 and 100 need the calendar when there is no
clock, because the powered-on day stops at 46. This change does not widen `awakeMin` (D1 keeps
`LifeRec`); the spec says so.

### D4: The day's surprise is a pure, seeded pick

New `src/core/today.{h,cpp}` (hardware-free, `test/test_today`):

- **The day** is `grove::dayNow` (03:00–03:00, no-clock fallback included), so a late tuck-in at 21:00
  and a 01:30 wake-up share one day, as stars do.
- **Scene kinds:** six visitors (butterfly, ladybug, snail, bird, hedgehog, frog) and two weathers: **wet**
  and **wind**. Wet is one scene kind, resolved when it is shown: a snow day in the snow season with a
  known date, else rain. So rain and the snow day can never be two "different" picks that look alike. A
  biome lists its visitors in a new trailing `Biome::visitors` bitmask, with 0 meaning all six. That
  keeps every world its own: a lagoon can have a frog and a bird but no hedgehog. A biome SHALL allow at
  least four visitors, so the candidate set is at least six.
- **Picking with a short saved history:** the candidates are the biome's visitors (with an icon) plus wet and
  wind, minus the last scene in `recent[0]`, minus any visitor in `recent[0..2]`. With at least six
  candidates and at most three removed, three or more always remain. The pick is `hash(day, slot) %
  remaining`. If art is missing and the set runs empty, the visitor-gap rule is dropped first, then the
  last-scene rule. The history only holds days that were seen, so a week with the device off doesn't count
  as variety, and the next seen day still differs from the last one the child saw. This replaces a
  history-free shuffle: with N as small as 8 and a biome mask, its boundary swaps could not keep both rules.
  The test simulates 1000 seen days for each slot, with the full mask and with a four-visitor mask, in and
  out of the snow season.
- **Fixed at first look:** the first time a day is evaluated, `scene` and `idea` are written to `"today"`.
  A change mid-day (a reveal adding the pond, the language, the season at midnight) then doesn't swap the
  surprise in the child's hands.

### D5: Today's idea is "can do now" only, and never a wish

The name is **idea** (`today::Idea`), not wish, because "wish" already means a need-ask. `today::pickIdea(day,
slot, ctx)` chooses from the ideas whose `ctx` allows them: a pond, swing or treehouse visit only once that
unlock exists (`grove::GroveState`); Catch, Memory, book, bath and cuddle always. "Kick the ball" is left out:
its picture would be the Fun wish's ball. It is not the same as the previous idea. **No idea looks like a
wish** (`visual-feedback`: daydreams never look like a wish): the bath idea is a bathtub, not soap, and the
cuddle idea is a hug, not a heart (a heart is the panda's daydream). Every idea picture also carries a small
idea mark (a sparkle in the bubble's corner), as the dream carries its "z". The bubble: in `bubbleTick`,
the idea takes the daydream's turn (same gate: no wish, Happy, awake, home, Normal), until
`flags.ideaDone`. Need wishes and the plug keep their precedence unchanged. A tap on the idea bubble uses
the wish → room path with a new mapping (visits → Grove, Catch / Memory → Games corner, book → Bedroom,
bath → Bathroom, cuddle → stays). The care sites already
call `careNote`/`careStar`. A new `todayNote(Idea)` beside them marks the idea done when it matches: a visit
of that unlock, a counted book, a game with ≥1 catch or pair, a finished bath, or a cuddle of ≥3 beats. The reaction: a heart burst, the dance pose played by `pet_view` (shown, not learned: no play point
and no trick change), and the banner "%s is zo blij!". At most once per day (`flags`). It then adds 1 to
`ideasDone` in `"wardrobe"`. When `life::ideaPieces` rises, a second banner "Een cadeautje voor %s!" is
queued, and the new piece pops on as the first banner leaves (`worn` = that piece, saved). The dance
never coincides with a party, which needs `Mode::Normal` and an idle pet, so the queue (3) has room
for two.

### D6: The morning order is the existing touch chain, plus the dream at the end

On a touch, in this order: growing-up party → milestone party (next touch) → grove reveal → birthday greeting
→ **dream**. The dream is due when `flags.dreamTold` is clear for today, the pet is hatched and named, it is not
the hatch day, and nothing ahead of it is pending or playing (`fx::bannerBusy()`, from D3). The dream is not
a banner. It shows in any mood (a grumpy morning still tells its dream), but not asleep or busy. It takes
the next bubble turn ahead of any need wish, for one 5 s showing, with a small "z" mark
drawn on the bubble. So a 07:00 Hunger of 25 doesn't hide it, and the banner queue (3) isn't touched. The
picture comes from `today::dreamFor(prevHighlight)`: the idea done yesterday (its icon), else the visitor
met yesterday (its icon), else the species' next daydream. At each day roll-over, the old day's highlight
moves into `prevHighlight` (only if `prevDay` is the day before; a gap gives a daydream).

### D7: Visitor, puddle and weather are boot-time objects in the Grove

- **The visitor:** one `lv_image` in the critter layer (behind the pet), created at boot and hidden. Its
  picture is the visitor icon (about 32 px, `img/ui`). It moves in whole-pixel steps at about 10 fps
  (invariant 11), each kind with its own path (flutter = a sine wave in the air, ladybug and snail = slow
  ground crawl, bird = hops, hedgehog = trot and stop, frog = leaps). Its box stays clear of the action bar
  and the unlocks. A tap (hit-tested before the unlocks in the grove tap handler) plays its move. The pet
  gazes toward it with a heart burst. After about 3 s it leaves the screen edge, and `flags.visitorMet` is
  saved. It is hidden at night, away, at school and in other rooms (it only animates while the Grove is
  shown).
- **Puddle / snow pile:** one custom-draw object (culled), procedural (a blue ellipse with a highlight / a
  white mound), at a new trailing `GroveLayout` spot (`puddleX`, `puddleDy`; 0 = the default, clear of the
  pond and the ball). A tap reuses the pond's splash visit (`pet_view::visit`), with a Flake or drop burst,
  and counts as a quick play exactly like an unlock visit. When the pet can't come, it only ripples or puffs.
- **Weather particles:** rain is a new `fx::Particle::Drop` (a small icon, fast fall). Wind is the existing
  Leaf with a new `fx::Motion::Blow` (sideways), and the grove's grass sway amplitude doubled. The snow day
  is Flake. The weather sets the ambient kind and motion for the day in place of the season's (the season
  still owns its horizon props). It uses the same ≤6 live of the 8 slots, so care bursts still evict it, and
  `pauseAmbient` still hides it indoors.

### D8: The wardrobe is built on open, like the namepad

`BTN_WARDROBE` (hanger icon) is the third Bedroom action. It is not-now (pale) when the pet has no piece,
or is asleep, away or at school (`applyStatus`). `src/ui/wardrobe.{h,cpp}` builds on `lv_layer_top()` on
open and deletes on close. It is a panel in the lower part of the screen that leaves the pet visible above.
It holds up to 16 owned tiles (3 party gifts, the 3 other styles' accessories, 4 milestone, 6 idea) plus
"nothing", and locked tiles: up to 4 milestones, the next idea piece (seven dots), up to 3 other styles'
accessories (care icon and bar), or before grown-up one "dag 7" tile, so it pages (two rows of four, a next arrow),
like the picker. It also has a close button. Each tile is a culled custom-draw
object calling `gift::drawPiece` at the tile's own anchor, and locked tiles draw a grey "?" and "dag N"
(`AgeFmt`). A new `Mode::Wardrobe` keeps the party, reveal, dream and bubbles waiting while it is open, so
nothing plays behind it. A tap wears the piece at once (`gift::wear(piece, now, pop)`) and saves `worn`. It
closes on its button, on dark, on sleep or leaving, or after 60 s idle. The free heap is logged at open and
close (`[wardrobe] heap`), to check that the build-on-open costs nothing once closed.

### D10: The other styles' accessories come from grown-up care

The style counters in `LifeRec` stop at grown-up (`noteCare` refuses a Grown record) and stay frozen; the
style is decided from them once. The grown-up count goes to new counters in `"wardrobe"` (`styleCount`), so
the life record and the settled style are untouched. `life::notePractice(wardrobeRec, cap, kind, ownStyle,
nowMs)` is called from the same `careNote` sites. It uses the same `CareKind` → style mapping and the same
`CareCap` (4 an hour per kind), counts only for a grown-up, skips its own style, and returns the accessory
when a count reaches its need. The need is the style weighting's `REF` (30 baths, 40 plays, 18 books or
tuck-ins, 18 snacks), which the existing code calls "six days of balanced care". Reusing it keeps one set of
numbers. Counting starts at 0, both at grown-up and for a pet already grown up when the blob is first created:
counting a pet's kid and teen history would hand a balanced pet two or three accessories at once on update
day, with nothing to work toward. The present reuses the idea present's banner (`IdeaPresent`) and pop. Its
locked tile draws the care button's icon (soap, ball, book, treat; the wardrobe is not the thought bubble,
so the wish-lookalike rule doesn't apply) with a progress bar.

*Alternative:* earn them with good-care days or ideas. Rejected: tying each accessory to its own kind of care
explains itself ("baths give the tiara") the same way the style does, and the child can choose what to work
toward.

### D9: Texts

New `TextId`s (NL / EN): `Milestone14` "%s is 2 weken!" / "%s is 2 weeks old!", `Milestone30` "%s is 1 maand!"
/ "%s is 1 month old!", `Milestone50` "%s is 50 dagen!" / "%s is 50 days old!", `Milestone100` "%s is 100
dagen!" / "%s is 100 days old!", `IdeaHappy` "%s is zo blij!" / "%s is so happy!", `IdeaPresent` "Een
cadeautje voor %s!" / "A present for %s!". The locked tile's day
reuses `AgeFmt`. Each fits 47 bytes with a 16-byte, 8-letter accented name (tested, as in style-reveal).

## Risks / Trade-offs

- **Art load:** the ten new pieces are procedural (no art). About 6 visitor icons, a hanger, a rain drop,
  and idea icons for pond, swing, treehouse, bathtub and hug, plus the idea mark (the book, catch and
  memory icons exist). The maintainer draws these in parallel. Until they
  land, a missing icon makes that visitor or idea not pickable (as a missing food draws nothing), so code
  can ship before art.
- **Frame cost:** the visitor is one more mover in the Grove. It updates only on whole-pixel steps at
  ~10 fps, so it should stay within the frame budget; measure it with the frame profiler on the device.
- **Heap:** two boot objects (visitor image, puddle) are small. The wardrobe is built only while open. The
  log line in D8 checks it.
- **Predictability:** the shuffle could repeat patterns across cycles. With N = 8 or 9 and a new
  permutation each cycle, a child won't notice.
- **Winter weather is mild:** until the end of February, the season already drifts snow, so a snow day
  differs from a normal winter day mainly by the snow pile. Wind and the visitors still vary the days.
- **The dream ahead of a need:** a hungry pet first shows a dream for 5 s. This is meant: it is the morning
  hello, once a day.
- **No upgrade risk to existing pets:** `"life"` is not touched. A fresh `"wardrobe"` means auto worn, so a
  grown-up looks exactly as before until its first milestone party, which plays at once for a pet past
  day 14.

## Open Questions

- **After day 100:** nothing for now (the maintainer's choice, 2026-12-19); decide nearer the time.
- **After the sixth idea piece** (about 42 ideas, some six weeks of daily ideas): ideas keep their happy
  reaction but give no more presents. More pieces can be added later by appending to the list.
- **Look of the ten new pieces and the visitors:** a quick mockup the child can react to before the art is
  drawn (as with the rooms).
