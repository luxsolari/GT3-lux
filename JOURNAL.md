# Journal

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
