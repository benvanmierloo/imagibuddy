# CLAUDE.md — imagibuddy

A kind, Tamagotchi-style digital pet for a child, on an ESP32 "Cheap Yellow Display" (ILI9341 240×320 +
XPT2046 touch). PlatformIO / Arduino / C++, LVGL 9.6. Swappable animals: each is one `Species` descriptor
plus a part set (`src/species/`, registered in `registry.cpp`).

This file is a map. It holds no facts that change with features (no counts, no status, no rules copied
from the docs). When something changes, update the doc that owns it, not this file.

## Where things live

| Need | Read |
|---|---|
| What the device must do (behaviour, numbers, scenarios) | `openspec/specs/<capability>/spec.md` (source of truth) |
| The rules in one page (what triggers what) | `docs/game-logic.md` (a summary of the specs) |
| How the code is built: layers, loop, power, swap, saves, rig, play | `docs/architecture.md` |
| **Invariants that freeze or break the device** | `docs/architecture.md` §6, plus §3 (runtime, display, power) |
| Commands, environments, simulator, art cut, debug keys and test flags | `docs/development-guide.md` |
| Adding an animal | `docs/adding-an-animal-agent.md` (agent playbook), README "Adding an animal" |
| Drawing art that cuts cleanly / the generation prompt | `docs/part-friendly-art.md`, `docs/PET_PROMPT.md` |
| What's in progress | `openspec list`; a change's `tasks.md`; `git log` |
| Open on-device checks | `openspec/runs/*/` logs; a change's `tasks.md` notes |
| Why a decision was made | the change's `design.md` under `openspec/changes/archive/` (e.g. "power-saving D7" is `2026-12-05-power-saving/design.md`; "AD-n" is `2026-07-01-swappable-animals/design.md`) |

## Before you touch…

- **render, effects, the rig, anything per-frame or allocating** → `docs/architecture.md` §6 (heap is tight,
  no PSRAM; one pet writer through `pet_view`; cull in custom draws; no layered opacity/scale).
- **sleep, backlight, boot, Wi-Fi/NTP, the care tick order** → `docs/architecture.md` §3 "Power" and the
  `power-saving` spec.
- **care, life, play rules** → the matching spec, then `docs/architecture.md` §11-13. Rule logic stays in the
  hardware-free core (`src/pet.*`, `src/core/`), covered by `bun native`. A rule change also updates its line in
  `docs/game-logic.md` (the public summary).
- **art** → never hand-edit `src/art/*` (generated); fix `tools/parts/<sp>.toml` or the art and re-cut.

## Everyday commands

`bun native` (host tests) · `bun compile` · `bun upload` (firmware + all art) · `bun run sim:shots` (look at the
PNGs) · `bun monitor` · `bun run help` lists the rest. Details: `docs/development-guide.md`.

## Working style

The maintainer works story by story, one commit per story, verifies on the physical device and often edits
art in parallel. Be direct and keep momentum. Commit or push only when asked; end commit messages with the
`Co-Authored-By` trailer. Behaviour changes go through OpenSpec (propose → apply → archive, syncing the delta
specs into `openspec/specs/`).

## graphify

This project has a knowledge graph at graphify-out/ with god nodes, community structure, and cross-file relationships.

Rules:
- When graphify-out/graph.json exists, use the graph before your first grep, search or source-file read for a codebase question, and put this rule in every subagent prompt that explores code. For a precise structural lookup, run a terse `file:line` command — `graphify def NAME`, `graphify callers NAME` / `graphify callees NAME` (add `--depth 3` for callers of callers), `graphify chain FROM TO`, `graphify importers FILE`, `graphify tests NAME`, or `graphify outline FILE`; `callers` already cross-checks with rg, so do not grep again to confirm. Use `graphify query "<question>"` for a broad question about how a feature spans files. Read raw files only for the lines these commands point to. Use `graphify path "<A>" "<B>"` for relationships and `graphify explain "<concept>"` for focused concepts. When the answer is under a Markdown heading, `graphify section "<heading>"` prints that section's text, so the .md need not be opened. These return a scoped subgraph, usually much smaller than GRAPH_REPORT.md or raw grep output.
- If graphify-out/wiki/index.md exists, use it for broad navigation instead of raw source browsing.
- Read graphify-out/GRAPH_REPORT.md only for broad architecture review or when query/path/explain do not surface enough context.
- After modifying code, run `graphify update .` to keep the graph current (AST-only, no API cost).
- A committed graphify-out/graph.json is rewritten whole on every build, so a large diff to it in a pull request is expected. Do not flag it as churn or suggest skipping the graph rebuild or its hooks.
