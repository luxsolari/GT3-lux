# Journal

## 2026-12-26 — Gloss paint was classed matte (branch `gt4r-sky-tint`)

- `cinema_aux.frag`: a car pixel on the frame alpha is matte only at exactly full alpha (> 0.996), not above 0.98. Gloss paint stores GS 0x7F (253/255 = 0.992); only 0x80 (255) skips the reflection.
- Found by false-colour stills and a temporary log of each car draw's alpha range: 88 draws had texture alpha 253..253, 363 had 255..255.
- Verified: stills with and without ray tracing, chase and cockpit, Nürburgring 12:00, 17:00, 19:12, 22:00 and Hong Kong; `gt3r_tests` without a disc 0 failures, 373 skipped. Frame rate and shimmer in motion unchecked. Alpha values read in one race only.

## 2026-12-26 — Clear coat and glass reflections (branch `gt4r-sky-tint`)

- `cinema_lighting.frag`: car paint and windows reflect by one Schlick law (F0 0.04 paint, 0.08 window), the reflected share taken from what is beneath; no separate day, night or ray-traced gains. Windows also show the reflection cube where no ray hit.
- Verified: stills with and without ray tracing; rear window at noon 13,23,31 -> 19,29,38; `gt3r_tests` without a disc 0 failures, 373 skipped. Frame rate unmeasured.

## 2026-12-26 — Lighting for a day/night cycle (branch `gt4r-sky-tint`)

- `CinemaSettings`: `sun_scale`, `sky_scale`, `albedo_vertex_color` (scenery albedo takes vertex colours).
- `cinema_lighting.frag`: albedo floor near black (0.03 turned dark surfaces one grey), lamps light the albedo and not a blend with the darkened picture, surface relief from albedo, wider headlamp pattern, flatter distance falloff on both lamp paths.
- `cinema_scene.cpp`: headlamps reach 130 m, dip less without ray tracing, wider cone. Affects every night race.
- Verified: `gt3r_tests` without a disc, 0 failures, 373 skipped; GT4R disc suite and stills. Frame rate unmeasured.

## 2026-12-25 — `DrawItem::color_tint` (branch `gt4r-sky-tint`, uncommitted)

- `BlendMode::Illuminate` / `kIlluminate`: Cs * Cd + Cd, a light on what is drawn.
- `DrawOptions::lights`: a ScreenBatch drawn over the graded picture, under the vignette.
- `DrawOptions::grade_after_cinema`: the full `post_grade` drawn over the tier3 picture instead of its mid-gray exposure.
- Per-channel colour on top of `tint`, so GT4R can colour everything but the sky by time of day. Items with it leave the fast pipeline.
- Verified: Release `gt3r_tests` without a disc, 0 failures, 373 skipped. No test covers the new field.

## 2026-12-25 — Merge upstream GT3 Revisited through 628077a

- Merged 38 upstream commits into `gt4r-expanded-event-rules` (`a576b52`), no conflicts.
- Verified: Release `gt3r_tests` without a disc, 0 failures, 373 skipped. No GT3 disc run.
- Also covered by GT4-lux's build and Spec II disc suite. Not pushed.

## 2026-12-24 — Synchronize the engine fork with current upstream

- Synced `GT3-lux/master` and local master to upstream `2a80d9a`. Merged that head into `gt4r-expanded-event-rules` as `428b29c`; preserved the previous branch at `backup/gt4r-expanded-event-rules-before-refresh-20261224` (`d493bd6`).
- Imports include the voice-mixer straight-pass implementation/typed work area, per-player rumble strength, batched guard-band clipping, Windows GLES probe handling and Android/Quest compute-sampling setup. The custom source delta against upstream remains the optional GT4 event fields and parser/formatter.
- Verified that the merged engine contains both GT4 upstream's selected engine commit `6607931` and the prior custom branch. This refresh intentionally takes current GT3 master as requested, including its rendering fixes beyond GT4's pin.
- Built the standalone `gt3r_tests` target in `%LOCALAPPDATA%/Temp/opencode/gt3-lux-upstream-build`, reusing dependency source checkouts but a separate build directory. Targeted mixer, clipping, rumble, mouse-setting and mod-event checks: **19 passed, 12 GT3-disc tests skipped, 0 failures**. Logs: `engine-refresh-configure.log`, `engine-refresh-build.log`, `engine-refresh-targeted-tests.log`.
- Parent GT4 also rebuilt with this engine: 28 targeted Spec II checks passed; 550 no-disc tests ran with the same 11 baseline input failures. Its isolated 32-car capture/install check matched the next 120 steps exactly.
- Open: GT3-disc integration and standalone GT3 application playtesting were not run. Parent GT4 journal records publication and recursive-checkout verification. Files: upstream's 17 changed paths, particularly `src/audio/voice_mixer.*`, `src/render/{gpu_model,view3d}.*`, `src/input/input_manager.*`, and their tests. No new PS2-native build target is introduced by this update.

## 2026-12-24 — Publish the shared dependency through GT3-lux

- Created the user-approved `luxsolari/GT3-lux` GitHub fork of `matt-pulsipher/GT3-revisited`. Local `origin` now names the fork; the original repository is retained as `upstream`.
- Prepared `gt4r-expanded-event-rules` for publication so GT4-lux can fetch its custom event-format commit. Its code remains based on GT4 upstream's engine pin `31db4682`; GT3's independently newer master is not substituted for that tested baseline.
- Verified GitHub fork parent/admin access, fetched the fork's master, and checked clean source state. Parent GT4 integration records the branch push, pinned commit, build/regression results and fresh recursive-checkout verification.
- No standalone GT3 application test was run for this repository-routing task. Files: this journal; repository-local Git remote configuration. Parent integration changes `.gitmodules` to the fork URL.

## 2026-12-24 — Persist GT4 player-relative opponent rules

- Branch `gt4r-expanded-event-rules` from upstream `31db4682`. Added `ModEventRace::opponent_cars` and parsing/formatting for `[raceN] opponent_cars = listed | class | model`, plus `qualifying = on` and `place = random`.
- GT4 Revisited implements the player-relative lineup generation; this engine change only preserves the shared event-file setting, including unknown-value warnings and bounded formatting.
- Verified through the parent GT4 Release build and its `mod_event_player_relative_rules_roundtrip` test (including qualifying/random), plus Spec II event-loading/lineup tests. GT3's standalone application behavior was not changed or tested for these rules.
- Ruled out storing a fixed reference car: the user requires matching the car entered at race launch.
- Files: `src/game/data/mod_event_def.h`, `src/game/data/mod_events.cpp`. Open: upstreaming this optional shared-format field.
