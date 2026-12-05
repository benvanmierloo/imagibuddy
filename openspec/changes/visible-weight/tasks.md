# Tasks

Each numbered group is one story: build it, check it (native, sim shots, or device), then commit. `bun native` stays
green after every group. Look-checks are headless sim shots you actually open. Device checks are short serial
captures with the debug keys (`F` = +1 h world time, `x` = snack, `p` = play, `i` = state, `w` = 10 s finger sweep,
`0` = frame profiler).

The working tree holds the uncommitted mock (`PetRig::setBodyWidth`, sim `--width`). Group 2 replaces it.

## 1. Weight drifts back toward 20

- [x] 1.1 In `src/pet.{h,cpp}`, add `WEIGHT_DRIFT_MS = 7200000` and an unsaved `weightAccum_`. Feed it the world
  time in `update()` (after the grandma/night returns and the school slowdown) and in `catchUp()` (one division, no
  floor). Each full interval moves weight 1 toward `WEIGHT_START` (design D1). Native tests in `test/test_pet`:
  - 30 → 26 after 8 h of world time; 12 → 14 after 4 h; 20 stays 20
  - a night-asleep pet keeps its weight over 10 h
  - school: 8 real hours at school move weight by 1 step
  - `catchUp(4 h)` takes 25 → 23
  - snack/play still add/burn on top (existing test stays green)

  Verify: `bun native` passes.
- [x] 1.2 Update the care section of `docs/architecture.md` (the weight line) for the drift. Verify: the doc names the
  2 h world-time step toward 20.
- [x] 1.3 Device check: snack with `x` until weight ≥ 30 (if Hunger reaches 100, `F` once and go on), `i`, then
  `F` ×4, `i`. Weight is 2 lower than before the `F`s. Keep the `[care]` lines in the run notes.
  - Done 2026-12-05 on the kid panda (night0, at=home): weight 32 → 30 over `F`×4. Run notes:
    `openspec/runs/2026-12-05-visible-weight/device-checks.md`.

## 2. Body width in the rig and the mapping

- [x] 2.1 Add `care::bodyWidth(uint8_t weight)` to `src/core/care.{h,cpp}` (design D2). Native tests: 10 → 0.85,
  14 → 0.925, 18/20/22 → exactly `1.0f`, 31 → 1.125, 40 → 1.25, 5 → 0.85, 50 → 1.25. Verify: `bun native` passes.
- [x] 2.2 In `src/rig/pet_rig.{h,cpp}`, replace the mock's `setBodyWidth`/`bw_` with `RigProportions::width`
  (default 1, in the tween). The neck x offset, `S_BODY`/`S_DIRT_BODY` position and `scale_x` use it; other
  BODY-attached parts move by their body-side edge (design D3). Update the header's rendering comment. Verify: the sim
  builds and `bun run sim:shots` output at width 1.0 is pixel-identical to before the change (compare `rest.png`,
  `baby.png`, `kick_extend.png` against a pre-change run).
- [x] 2.3 Sim: `--width F` sets the width through the proportions (works with `--baby` and `--stage`); add
  `weight_slim.png` (0.85) and `weight_round.png` (1.25) to `tools/sim/shots.sh`; document the flag in
  `docs/development-guide.md`. Verify: `bun run sim:shots all`, open the two shots per species: heads unchanged, tails
  and books attached, feet in place.
- [x] 2.4 Update `docs/architecture.md` §9 "Proportions" for the width axis (body-only stretch, rider edge rule,
  18..22 = plain blit). Verify: the section names `width` and the rider rule.

## 3. Panda shoulders

- [x] 3.1 In `tools/parts/panda.toml`, narrow the hidden neck/shoulder strip under the chin (`body_top_y`,
  `neck_top_y`, `neck_inset`; design D6) and `bun run cutparts panda`. Verify: sim `--width 1.25` (normal and
  `--emotion sick`) shows no dark wedges beside the chin, and `--width 1.0` still shows no gap between head and body.
- [x] 3.2 Check every other species at `--width 1.25` for the same artefact (the 2.3 shots); fix any in its toml the
  same way. Verify: shots clean for all species; flash total from the cut tool still within budget.

  - Done: panda `neck_top_y` 560→640, `neck_inset` 4→10 (art −10 KB). Groundhog (`split = "line"`, no neck keys):
    new opt-in `overlap_stretch`/`overlap_min_px` in `tools/cut_parts.py` (absent = old output); groundhog uses
    1.25 / 5, so head lifts up to 5 px stay gap-free at 1.0 and the 1.25 shelf shrinks to a small lip (Ben accepted the lip
    2026-12-05; the scenario "Nothing pokes out" now allows a thin lip). Duck/cheetah dark pixels are their own neck outline, stretched, not
    hidden band: left as is. Dragon, flamingo, giraffe clean. Art total 60.2% of APP_BUDGET; flash 74.9%.

## 4. Weight shows on the device

- [x] 4.1 `src/anim/pet_view.{h,cpp}`: keep the stage proportions and the width separately; `setProportions` keeps the
  width; new `setBodyWidth(w, tweenMs, now)` (design D4). Verify: `bun compile`.
- [x] 4.2 `src/main.cpp`: apply `care::bodyWidth(pet.weight())` with no tween in `applyStageProfile()` and with a
  600 ms tween in the care-state-changed block when weight changed; widen `stagePetBox()` about the feet by the width
  target (design D5). Log the width in `logCare`. Verify: `bun compile`; sim `--width 1.25 --sleep-blanket` shows the
  blanket covering the body.
  - Done (sim + compile): the sim's blanket box is a copy of `stagePetBox()` sharing `stageBoxAbout()` (src/ui/rect.h),
    so the shot proves the box formula, not the firmware call path. The bath uses `petBox()` (the full sprite box) and
    the catch game hits the mouth, so neither follows the width (they never used the stage box); a follow-up if the bath
    feels tight on a round pet. `[care]` lines gain `w%.2f` (the width target): `caught up`/`snack`/`meal` print before
    the width is applied, so only `change` and `state` (`i`) show the applied width.
- [ ] 4.3 Device check: from weight 20, snack until ~32 (`x`, meals in between): the body widens smoothly after each
  snack past 22, head unchanged. Swap to another animal and back: each keeps its own width. `p` a few times: it slims a
  little. Reboot: the width comes back from the saved weight.
  - Serial part PASS 2026-12-05 (kid panda): every `[care] change` `w` matched `care::bodyWidth` from 12 to 40; swap to
    the duck (23, w1.01) and back kept each width; `p`×3 slimmed 40 → 37; reboot restored w1.21. Open for Ben: the
    on-screen look (smooth widening, head unchanged) and the groundhog's lip.

## 5. Frame time

- [x] 5.1 Device check with `-DDEBUG_KEYS`: at weight 40 on a grown-up, `0` then `w`: the 10 s sweep averages
  ≤ 33 ms; at weight 20 still ≤ 20 ms (spec "Rig frame time"). If over, apply the design's fallback (body slot
  nearest-neighbour or max width 1.2) and re-measure. Record the numbers in the run notes.
  - Done 2026-12-05 (grown-up via the new `Y` key, 10 s sweep): widening adds ~0.5–4 ms (window noise). Pet cost
    (refresh minus pet hidden), panda w1.25: 26–29 ms snow / 20 ms decor off (≤ 33, PASS); w1.00: 24.9 / 19.9 ms.
    Whole refresh exceeds both limits even at w1.00 (panda 43.7 ms snow, 29.3 decor off): the scene and snow decor,
    which predates this change (see `openspec/runs/2026-12-04-glow-up/frame-time-regression.md`). Accepted by Ben on
    pet cost; the spec now defines the metric (pet cost, decor off); no fallback applied.

## Workflow follow-up

- Archive the change after the device checks, syncing the `care-rules` and `pet-rig` deltas into `openspec/specs/`.
