# Tasks

One story per group, one commit per story. New debug keys: pick letters still free in the firmware debug key
table of `docs/development-guide.md`, and add them there in the same story. Device checks use `-DDEBUG_KEYS`
(and `-DLIFE_DEMO` where it helps), the existing `+1 day` life key, and stay under ~15 min.

## 1. Pieces and milestones in the core

- [x] 1.1 In `src/core/life.{h,cpp}`, add `Piece` (design D2, 16 pieces + None), `milestoneFor(day)` (D3: 0..4 at days 14/30/50/100), `milestonePiece(m)`, `ideaPieces(ideasDone)` (`min(n/7, 6)`), `piecesOwned(gifts, msPieces, ideasDone, out[])`, `wornPiece(gifts, msPieces, ideasDone, worn)` (0 = auto as `wornGift`, 0xFF = none, an unowned choice falls back to auto), and `newestGiven(giftsBefore, giftsAfter, msBefore, msAfter)` (the piece a commit puts on, design D3); verify that `bun native` compiles
- [x] 1.2 In `test/test_life`, add tests: `milestoneFor` at days 1, 13, 14, 29, 30, 49, 50, 99, 100, 400; skipped milestones give every piece in (old, new]; `wornPiece` with auto matches `wornGift` for every 6-bit gifts value and no milestones; auto picks the newest milestone piece; a chosen idea piece, "nothing", and an unowned choice; `ideaPieces` at 0, 6, 7, 13, 14, 42, 500; `newestGiven` for the kid, teen, grown-up and skipped-stage commits and a skipped-milestone commit (a kid that chose "nothing" gets the star clip at the teen party); verify with `bun native`, all green

## 2. The wardrobe save and the new pieces on the pet

- [ ] 2.1 Add `src/io/wardrobe_save.{h,cpp}`: NVS key `"wardrobe"`, magic 0x57, v1, one record per slot (`milestone`, `msPieces`, `ideasDone`, `styleGifts`, `styleCount[4]`, `worn`) as in design D1, all of it from the start so the layout stays v1, `static_assert` on its size, absent or unknown data starts fresh (all zero), `[wardrobe]` load/fresh log lines, written at once by a `commit()` call; load it at boot after `save::restoreLife`; verify that `bun compile` succeeds and that boot logs `[wardrobe] fresh` on the device, then `[wardrobe] load v1` after a restart
  > **Note (2026-12-19):** done: `src/io/wardrobe_save.{h,cpp}` (84 B v1 blob, sanitized load, fresh written at once), loaded after `save::restoreLife`, `[wardrobe]` line per animal at boot and on `l`; `bun compile` (also with `-DDEBUG_KEYS`) and `bun native` pass. Still open, for the maintainer: on the device, boot logs `[wardrobe] fresh (no record)`, then `[wardrobe] load v1` after a restart; and the rainbow band draws cleanly on the board (its arch narrows the layer clip, which the sim with full frames does not test).
- [x] 2.2 In `src/ui/gift.{h,cpp}`, switch `wear()` and `worn()` to `life::Piece`, split the shapes into `drawPiece(dc, piece, ax, ay, hw)`, and add the four milestone and six idea pieces (flower crown, party hat, rainbow band, golden crown, sun hat, beanie, bunny ears, headphones, feather, cherry clip) in head units, widening the tick's box if one reaches further; `main.cpp` wears `life::wornPiece(…)` everywhere it used `wornGift`; verify with `bun compile`, and with a sim shot per new piece (add a `--piece NAME` sim flag, documented in the sim table) at grown-up and baby proportions, each piece sitting on the head
- [x] 2.3 In `docs/architecture.md` §5, add the `"wardrobe"` row; in §11, note that the worn piece is `life::wornPiece` (choice, else newest); verify by reading both sections

## 3. Milestone parties

- [x] 3.1 In `src/core/text.{h,cpp}`, add `Milestone14/30/50/100` (design D9); in `test/test_text`, format each in both languages with "Mochi" (exact strings) and with a 16-byte, 8-letter accented name, each at most 47 bytes; verify with `bun native`, all green
- [x] 3.2 Add `fx::bannerBusy()` (a banner showing or queued). In `src/main.cpp`, give `s_party` a kind: a milestone party is pending when `celebrated == Grown` and `life::milestoneFor(currentDay) > milestone` (D3), and starts at the same gate after any stage party, and only when `!fx::bannerBusy()`; it skips the size tween, shows confetti and the milestone banner, and at the pop adds every skipped piece, sets `milestone` and commits `"wardrobe"`. Every party commit, stage ones included, sets `worn = life::newestGiven(…)`; log `[life] milestone …`; verify with `bun compile`
- [ ] 3.3 On the device, with network time (without it the life day stops at 46, so `g` can't reach day 50): with a grown-up, use `g` (+1 life day) up to day 14 and touch: one party, "… is 2 weken!", the flower crown pops on; restart: no second party. Then jump past day 30 and 50 at once: one party for day 50, and the party hat and rainbow band are both owned (`[wardrobe]` dump). Keep the capture under ~15 min, log it in `openspec/runs/<date>-fresh-days-and-wardrobe/`
  > **Note (2026-12-19):** done: the milestone party in `main.cpp` (`milestoneDue`, `startMilestoneParty`, `popMilestone`, the reveal waits for it, `7` starts it without a touch), `bun native` and `bun compile` (also `-DDEBUG_KEYS`) pass; a sim look-shot of the banner with the flower crown (`--piece flowercrown --banner "Mochi is 2 weken!"`, the sim does not run the party logic). `g` moves the calendar day with network time (it shifts `hatchEpoch`), so it reaches day 50. Still open, for the maintainer: with `PLATFORMIO_BUILD_FLAGS=-DDEBUG_KEYS bun upload` (not `LIFE_DEMO`: it ignores the calendar, so its day stops at 46) and network time, a grown-up under day 14: `g` until `[life] DEBUG: +1 day -> day 14`, touch: `[life] milestone start: … 0 -> 1`, "… is 2 weken!", the flower crown pops on, `[life] milestone done: … milestone 1 pieces 0x1 … worn 7`; restart: boot `[wardrobe] … ms=1 pieces=0x1`, a touch plays no party. Then `g` up to day 50 without touching, touch: one party (`1 -> 3`), the rainbow band on, `l` shows `ms=3 pieces=0x7 worn=9`. Log it in `openspec/runs/2026-12-19-fresh-days-and-wardrobe/`.
- [x] 3.4 In `docs/game-logic.md` "Growing up", add the milestone rows (days, banners, pieces, "needs network time past day 46"); verify by reading the section

## 4. The wardrobe

- [ ] 4.1 Add the hanger icon (`img/ui/`, a row in `tools/ui_icons.py`, `bun run icons`), `ui::BTN_WARDROBE` as the third Bedroom action, and its not-now state in `applyStatus` (no piece, asleep, away, school); keep `SIM_ACTIONS` in step; verify with `bun run sim -- --shot x.png --page 0` (bedtime, BOOK, wardrobe) and `--not-now` on it
- [ ] 4.2 Add `src/ui/wardrobe.{h,cpp}` (design D8): built on `lv_layer_top()` on open, deleted on close; owned tiles via `gift::drawPiece`, a "nothing" tile, locked milestone tiles ("?" and `AgeFmt` day), the next idea piece's locked tile with seven dots, the worn tile marked, paging two rows of four, a close button; a tap wears the piece with its pop and commits `worn`; a locked tile wiggles; `[wardrobe] heap` at open and close; verify with a `--wardrobe` sim shot (documented) for a grown-up with 2 milestones and 9 ideas, both pages
- [ ] 4.3 In `src/main.cpp`, add `Mode::Wardrobe` (party, reveal, bubbles and dream wait), and close on the close button, dark, sleep or leaving, and 60 s without a touch; verify with `bun compile` and on the device: open, choose the bow, close, restart (still the bow), choose "nothing", swap species and back (still nothing), leave it open 60 s (closes); the heap at close matches the heap before open within 1 KB
- [ ] 4.4 In `docs/game-logic.md`, add a "Wardrobe" section (what pieces exist, how each is earned, one worn at a time); in `world-rooms` order, update the room bar line if `docs/architecture.md` lists it; verify by reading

## 5. The day's surprise in the core

- [ ] 5.1 Add `src/core/today.{h,cpp}` (design D4, D5): `Scene` (six visitors, wet, wind), `wetLooksLikeSnow(seasonIsSnow, dateKnown)`, `Idea` (pond, swing, treehouse, book, catch, memory, bath, cuddle), `pickScene(day, slot, candidatesMask, recent[3])`, `pickIdea(day, slot, unlocks, yesterdayIdea)`, `ideaMatches(idea, careEvent)`, `dreamFor(prevHighlight, prevDay, today)`, and the day roll-over of a slot's state; add it to the native build; verify that `bun native` compiles
- [ ] 5.2 Add `test/test_today`: 1000 simulated seen days (with `recent` fed back) for each of 8 slots, with all six visitors and with a four-visitor mask, never repeat the last scene and never bring a visitor back within 3 seen days; the same inputs always give the same scene; an emptied candidate set (missing art) still returns a scene; wet looks like snow only in the snow season with a known date; a biome without hedgehogs never gets one; no pond idea without a pond, never yesterday's idea; the dream picks yesterday's idea, then its visitor, then a daydream, and a daydream after a gap; verify with `bun native`, all green
- [ ] 5.3 Add `src/io/today_save.{h,cpp}`: key `"today"`, magic 0x54, v1, per slot as in design D1, fresh on absent or unknown data, written on met, done and told; the scene and idea are fixed in it on the day's first look, and `recent` shifts at the roll-over; add a debug key that advances the grove day by one (the life key `g` doesn't move it) and rolls `"today"` over; verify with `bun compile`, and on the device that a restart keeps the day's scene and idea, and the new key gives a new day (`[today]` log line at boot and at roll-over)

## 6. Today's idea

- [ ] 6.1 Add the idea icons (pond, swing, treehouse, bathtub, hug) and the idea mark to `img/ui/` and `bun run icons`, reusing the book, catch and memory icons (never the food, drink, ball, soap or medicine wish pictures); an idea without an icon is never picked; verify with a sim `--wish idea:NAME` shot (documented) for each idea, each showing the mark
- [ ] 6.2 In `bubbleTick`, let the idea take the daydream's turn until it is done (D5), and map a tapped idea bubble to its room; verify with `bun compile` and the sim shot
- [ ] 6.3 Add `todayNote(…)` at each care site (unlock visit, counted book, game with ≥1 catch or pair, finished bath, cuddle of ≥3 beats); on a match, play the hearts, the dance pose (not learned) and `IdeaHappy`, mark it done, add 1 to `ideasDone`, and on a new idea piece queue `IdeaPresent` and pop the piece on; add both texts with `test/test_text` checks (exact strings, ≤47 bytes with a 16-byte name); verify with `bun native` and `bun compile`
- [ ] 6.4 On the device: with a debug key that sets today's idea, do it: hearts, dance, "… is zo blij!", and a second visit gives nothing; set `ideasDone` to 6 with a debug key, do the idea: "Een cadeautje voor …!" and the sun hat; restart: no second dance that day, and the count is 7; under ~15 min, logged in the run folder
- [ ] 6.5 In `docs/game-logic.md`, add a "Today's idea" section (what can be an idea, where it shows, what doing it gives, presents every 7); verify by reading

## 7. The visitor

- [ ] 7.1 Add the six visitor icons to `img/ui/` and `bun run icons`; add the trailing `Biome::visitors` mask (0 = all six) and set it where a world needs fewer; a visitor without an icon is never picked; verify with `bun compile` (every species descriptor still compiles)
- [ ] 7.2 Add the visitor object (design D7): created at boot in the critter layer, hidden by default, its own path per kind in whole-pixel steps at ~10 fps, shown only in the Grove while home, awake and in daytime, until met; a tap plays its move, the pet gazes over with hearts, it leaves after ~3 s, and `met` is saved; verify with a `--visitor NAME` sim shot (documented) for each kind, and on the device with a debug key that sets the scene: tap, leave, restart, not back; the frame profiler shows the Grove's frame time within the scene budget with the visitor moving
- [ ] 7.3 In `docs/game-logic.md`, add the visitor to a "Every day" section; verify by reading

## 8. Weather

- [ ] 8.1 In `src/ui/fx.{h,cpp}`, add `Particle::Drop` (its icon via `bun run icons`) and `Motion::Blow`; the grove's grass sway gets a wind factor; verify with `bun compile` and a `--weather rain|wind|snow` sim shot (documented) of each
- [ ] 8.2 Add the puddle / snow-pile object (D7: boot-time, culled custom draw, the trailing `GroveLayout` `puddleX`/`puddleDy`, default clear of the pond and the ball); a tap starts the splash visit as a quick play, or only ripples or puffs when the pet can't come; the weather replaces the season's drift in the Grove for the day, and the horizon props stay; verify on the device with the scene debug key: rain + puddle jump (Fun rises as a quick play), wind, and the snow day in December; under ~15 min, logged
- [ ] 8.3 In `docs/game-logic.md`, add weather to the "Every day" section; verify by reading

## 9. The morning dream

- [ ] 9.1 In `bubbleTick`, a due dream (D6) takes the next turn ahead of any wish, in any mood, for 5 s with the "z" mark, once per day, after the party, milestone, reveal and birthday greeting (`fx::bannerBusy()` clear); record the day's highlight when the idea is done or the visitor met; verify with `bun compile`, a `--dream` sim shot (documented), and on the device: do the idea, use the grove-day key (5.3), touch: the reveal (if pending), then the dream of that idea ahead of the morning food wish; restart: no second dream
- [ ] 9.2 In `docs/game-logic.md`, add the dream and the morning order to the "Every day" section, and in `docs/architecture.md` §5 add the `"today"` row; verify by reading both

## 10. The other styles' accessories

- [ ] 10.1 In `src/core/life.{h,cpp}`, add `notePractice(…)` and the `styleGifts` / `styleCount` handling (design D10: grown-ups only, not its own style, the shared `CareCap`, needs = `REF`), and include `styleGifts` in `piecesOwned` / `wornPiece` / `newestGiven`; in `test/test_life`, test a foodie's 30th counted bath earning the tiara, the 4-an-hour cap, no counting for a teen or for the own style, saturation, and that the style and `LifeRec` stay unchanged; verify with `bun native`, all green
- [ ] 10.2 Call `notePractice` at each `careNote` site, and on an earned accessory queue `IdeaPresent` and pop it on after the care animation (`worn` = it, commit); verify with `bun compile`, and on the device with a debug key that sets a count one short: one more bath gives the banner and the tiara, and a restart keeps it
- [ ] 10.3 In `src/ui/wardrobe.cpp`, add the locked style tiles (care icon and progress bar) for a grown-up and the single "dag 7" tile before it; verify with the `--wardrobe` sim shot for a grown-up foodie with 15 baths, 0 plays and 18 books (tiara half, sweatband empty, nightcap earned) and for a kid
- [ ] 10.4 In `docs/game-logic.md` "Wardrobe", add the table of the other style accessories (care, count, 4 an hour, from grown-up on); verify by reading

## Workflow follow-up

- Show the maintainer (and the child) a mockup of the ten new pieces and the six visitors before drawing the art (design Open Questions).
- Archive the change and sync the deltas into `openspec/specs/` (`life-stages`, `world-rooms`, `visual-feedback`, and the new `daily-surprises` and `wardrobe`).
