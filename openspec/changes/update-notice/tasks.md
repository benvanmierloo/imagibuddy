# Tasks

Each numbered group is one story: build it, check it, then commit. `bun native` stays green after every group. Groups 1-4 need no board. Group 5 does, and it decides whether the branch is merged.

## 1. The version and the rule

- [x] 1.1 Add `src/core/version.{h,cpp}` (design D5): `FW_VERSION "1.1.1"`, `Version`, strict `parse`, `newer`. Add the file to `env:native`'s `build_src_filter`. Verify: `bun compile` and `bun native` build.
- [x] 1.2 Add `test/test_version`: 1.10.0 over 1.9.0, equal, older, each part deciding; refused: empty, `1.2`, `1.2.3.4`, `v1.2.0`, `1.2.x`, HTML, a 4-digit part, leading space; accepted: a trailing newline or CRLF; `FW_VERSION` parses. Verify: `bun native` passes.
- [x] 1.3 Document where the version is bumped in `docs/development-guide.md`. Verify: the text names `src/core/version.h`.

## 2. The nightly request

- [ ] 2.1 Add `src/io/update_check.{h,cpp}` (D4, D6, D7): the guarded fetch with its time limits, the NVS value, `available()`, the `[update]` log lines, and the two test flags (D10). Verify: `bun compile` succeeds; note the firmware size before and after in the commit message.
- [ ] 2.2 Call it from `syncTime()` after a successful sync on a `TimeCheck` boot, before Wi-Fi goes off (D1). Verify: by reading, no other boot path reaches it without `UPDATE_CHECK_ANY_BOOT`; a build with each test flag compiles.
- [ ] 2.3 Update `docs/architecture.md` (the nightly check in §3 "Power", the module, the reason for `setInsecure`), the test flags in `docs/development-guide.md`, and add a line on the version request to the README's setup section. Verify: no doc still says the time request is the only outside traffic.

## 3. What the grown-up sees

- [ ] 3.1 Add the dot to the picker's gear (D8). Verify: compiles with `UPDATE_FAKE_LATEST`; the gear's size, callbacks and hold time are unchanged in the diff.
- [ ] 3.2 Add `fw`, `update` and `updateUrl` to `/cfg.json`, and the footer and news box to `portal.html` in NL and EN (D9). Verify: open the page in a desktop browser against a stub `/cfg.json`, in both languages, in the cases first-time, settings without news and settings with news.

## 4. The public page

- [ ] 4.1 Add `site/version.txt` (`1.1.1`), `site/index.html` (NL and EN, "no update yet" text) and `.github/workflows/pages.yml` (D3). Verify: the page opens locally; `version.txt` equals `FW_VERSION`; the workflow only runs for `site/` on `main`.
- [ ] 4.2 Document how to announce a version in `docs/development-guide.md`: publish the release, update the page, then raise `version.txt`. Verify: the steps name each file.

## 5. On the board

- [ ] 5.1 Measure with `UPDATE_CHECK_ANY_BOOT` and `UPDATE_URL` set to a reachable HTTPS file: free heap and largest block before, the lowest free heap during, the stack low-water mark, the duration. Set the D7 guard from the result. Verify: logged in `openspec/runs/<date>-update-notice/device-checks.md`, five boots in a row without a failure or crash.
- [ ] 5.2 Check the free heap in the running pet against the build without this change. Verify: the difference is logged and under 1 KB.
- [ ] 5.3 Failures: unreachable address, a 404, an HTML answer, a server that never answers. Verify: each boots normally, ends within 20 s and keeps the remembered version.
- [ ] 5.4 A real nightly check, with `TIME_CHECK_MIN` moved close: screen dark throughout, one request, back to sleep. Verify: serial log in the run file.
- [ ] 5.5 With a newer version known: the dot on the gear, the 3 s hold, the line in settings on a phone, still there after a power cut, gone after installing a build with that version. Verify: noted in the run file.

## Workflow follow-up

- If group 5 fails and cannot be fixed, delete the branch.
- If it passes: the maintainer switches on GitHub Pages, merges, checks both addresses, and releases 1.1.1 before the gift is wrapped.
- Archive the change and sync its specs.
