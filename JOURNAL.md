# Journal

## 2027-01-02 — Only paint on the ground changes the surface record's color

- With lamps lit, all under a see-through roof turned white when seen from above: the pass for road paint mixed any level see-through layer into the color of whatever lay below it.
- The paint now has a pass of its own, after the surfaces, that reads their depth and leaves out a layer more than 12 cm above what is under it.
- Verified through GT4 Apex-Spec on Windows (Vulkan): the pit's view from above at night, and the lines of two circuits still there. Engine tests: 0 failed, 408 skipped. Metal not looked at. The header was made without `spirv-opt`, as before.
- Files: `src/render/cinema_pass.cpp`, `src/render/shaders/cinema_aux_decal.frag`.

## 2027-01-02 — Upstream merged (88 commits)

- `cinema_lighting.frag`: both sides had taken texture slot 10. The relief map (`u_sf`) keeps it, upstream's `u_road_sun` is 11; the pass binds 12. 64 lights kept. Both headers regenerated without `spirv-opt`.
- Verified: this engine's tests, none failed (408 skipped, no disc); stills through GT4 Apex-Spec on Windows (Vulkan). Metal and this engine's own game not looked at.

## 2027-01-01 — Painted lights and bare lamp lenses in the emissive pass

- `mark_baked_lights` (`scene/surface_maps.h`) marks unlit surfaces as bright as a light with their vertex colors (`scene::kBakedLight`); `CinemaOptions::baked_glow` draws them, each texel by how bright it is. Off by default.
- `scene::kBareLens` with `DrawItem::bare_lamps`: the red of a car's picture beside a lamp that has no emitting lens lights up while the lamp is on.
- Also marked `scene::kLampCover` (the entry for it was missing): a clear cover over a lens is left out of the surface record's depth, where it hid the lens's light.
- The scenery's lights and the bare lenses are culled by their faces with ray tracing off too; the cars' own lenses as before.
- The header was made without `spirv-opt`, as before. Pitfall: the build does not run `compile_shaders.py`; an edited shader without a new header changes nothing and reports no error.
- Verified: this engine's tests, none failed (394 skipped, no disc). Stills through GT4 Apex-Spec on Windows (Vulkan), ray tracing on and off. Metal and this engine's own game not looked at; nothing in it uses these yet.
- Files: `src/scene/{model.h,surface_maps.*}`, `src/render/{cinema_pass,gpu_model}.*`, `src/render/view3d.h`, `src/render/shaders/cinema_emissive.frag`, `tests/test_surface_maps.cpp`, `docs/dev/RENDERING.md`.

## 2026-12-31 — The see-through ghost car under full lighting

- The optional passes took an item with `half_samples` for solid: the surface record holds one sample a pixel, and the lamps then lit the ghost in full.
- `cinema_aux.frag`: such an item is written in every other column alone and marked in the normal's alpha. `cinema_lighting.frag` evens out each pair of columns after the lighting: half the item's light, half that of what is behind it. Without MSAA this also removes the dither's dots.
- It casts no shadow in these passes, is not in the ray tracing tree, and has no lamp glow: its far lamps shone through its body in the columns it leaves free.
- Ruled out: leaving it out of the record (gone at night, as only lamps light the picture then); marking it over the surface behind and brightening its unlit picture (blue and flat, the hour's grade takes the other colors).
- The four headers were made without `spirv-opt`, as before.
- Verified through GT4 Apex-Spec on Windows (Vulkan): its test `ghost_see_through_under_the_lamps` and stills. Not run: this engine's own tests. Metal not looked at.
- Files: `src/render/{cinema_pass,rt_bvh}.cpp`, `src/render/view3d.h`, `src/render/shaders/cinema_{aux,lighting}.frag`.

## 2026-12-31 — A model drawn in other pictures

- `GpuModel(ctx, shape, pictures)`: another model's buffers and textures with some textures replaced, for the same wheel on another tire. It releases only what it replaced; the `shape` must outlive it and must not change its geometry or textures. Nothing in this engine's own game uses it yet.
- Verified: this engine's tests, none failed (394 skipped, no disc); stills through GT4 Apex-Spec on Windows (Vulkan). Metal not looked at.
- Files: `src/render/gpu_model.{h,cpp}`, `docs/dev/RENDERING.md`.

## 2026-12-31 — Rear lamps, stickers, rims and clear coat at night; surface maps without ray tracing

- `lamp_glows`: rear lamps of a running car keep a least size on screen (4.5 % of the picture's height, less from 60 to 300 m).
- `cinema_pass.cpp`, `cinema_aux.frag`: a car's blended layer without depth writes is a sticker, not glass; a wheel's blended picture that writes depth is a cut-out rim, not glass. Both were black at night.
- `cinema_lighting.frag`: the clear coat's reflection is no longer dimmed with the night; headlamps' light on a car follows the diffuse rolloff (it went negative on stickers). `cinema_rt_reflect.comp`: only the unlit part of what is reflected is dimmed; the 16 lights are those nearest the camera's focus, not the list's first.
- `GpuContext::set_surface_maps`: its own switch, apart from ray tracing.
- The five headers were made without `spirv-opt`, as before.
- Verified: stills through GT4 Apex-Spec on Windows (Vulkan), ray tracing on and off. This engine's tests, none failed (394 skipped, no disc). Metal and this engine's own game not looked at.

## 2026-12-31 — Relief, gloss and glow maps made from the textures

- `scene/surface_maps.{h,cpp}`: a relief and gloss map from a texture's own picture, and a glow map by a rule of the game's. `GpuModel` uploads them, full lighting reads them; a model without them looks as before. Nothing in this engine's own game asks for them yet.
- The surface record has a fourth target (normal, gloss, whether there is a map); the emissive pass draws scenery that glows, and blended textures with an animated palette in their live colors. `docs/dev/RENDERING.md`, "Surface maps".
- `ClutPlayer::hold_signal()`: a start signal held lit or dark, for a game that wants its lamps to follow the race.
- Pitfall: brightness is not height. Broad stains and strong colors are left flat, or painted signs come out embossed.
- The five headers were made without `spirv-opt`, as before.
- Verified: `tests/test_surface_maps.cpp`, `clut_player_start_signal`; this engine's tests, none failed (394 skipped, no disc); stills and frame time through GT4 Apex-Spec on Windows (Vulkan). Metal and this engine's own game not looked at.
- Files: `src/scene/surface_maps.{h,cpp}`, `src/scene/model.h`, `src/render/cinema_pass.{h,cpp}`, `src/render/gpu_model.{h,cpp}`, `src/formats/clut_animation.{h,cpp}`, `cinema_aux.frag`, `cinema_lighting.frag`, `cinema_emissive.frag`.

## 2026-12-31 — Dry road, tunnels and glass no longer grey under lamps

- `cinema_lighting.frag`: the lamps' highlight on a dry road is weaker and rougher (paint on it less so), and highlights on road and scenery take a normal and a gloss from the albedo's brightness, within 45 m. Before, over half the light on a road under trackside lamps was colorless highlight. Every night race's dry roads change; wet roads and car paint do not.
- `cinema_aux.frag`: baked shade under 0.6 is lifted out of walls' and roofs' albedo (the road had this already). In tunnels the albedo fell under the lamps' floor and every texel was the same grey; the floor went from 0.002 to 0.0005. The lift is added, not scaled: scaling turned nearly black vertex colors red and blue. Foliage (cutouts) keeps its shade, or it glows.
- Scenery's highlight follows its albedo: dark masonry hardly shines.
- Windows scatter no light in either mode; without ray tracing they turned solid grey under strong lamps.
- Ruled out as causes, by leaving each out: bloom, SSGI, the diffuse rolloff. Applying the rolloff to the light instead of the lit color made paint greyer.
- Pitfall: a normal from brightness draws a dark outline around painted lines; steep steps are damped (`grain`).
- The four headers were made without `spirv-opt`, as before.
- Verified: stills through GT4 Apex-Spec on Windows (Vulkan), ray tracing on and off; this engine's tests, none failed (394 skipped, no disc). Metal and this engine's own game not looked at.
- Files: `src/render/shaders/cinema_lighting.frag`, `cinema_aux.frag` and their headers.

## 2026-12-31 — 64 lights a frame

- `render::kMaxCinemaLights`, was 48. The tiles' and the visibility masks already held 64 bits; three shaders hold the same number (`cinema_lighting.frag`, `cinema_light_cull.comp`, `cinema_rt_shadow.comp`). 64 is the end for this layout: more needs a third mask word, and the lighting pass's uniform block is at 3456 of the 4096 bytes SDL allows (asserted in `cinema_pass.cpp`).
- The three shaders' headers were made without `spirv-opt` (not on the machine), as the road paint's. Regenerate them with the full tools before a release for phones.
- Verified: through GT4 Apex-Spec on Windows (Vulkan), stills and frame times alike before and after. This engine's own game and Metal not built.
- Files: `src/render/cinema_pass.{h,cpp}`, `src/race/cinema_scene.h`, the shaders above.

## 2026-12-31 — Road paint in the G-buffer's albedo

- `cinema_aux_decal.frag`, a third phase of `encode_aux`: the scenery's level, light-colored blended layers over the albedo target alone. The G-buffer left blended layers out, so lane lines and kerb paint vanished where lamps were the only light. Painted shadows and tyre marks stay out, so beams do not sink into them.
- Its header was made without `spirv-opt` (not on the machine): the SPIR-V is glslang's own. Regenerate it with the full tools before a release for phones. The Metal text of two unedited shaders reproduced exactly with the same tools.
- Verified: stills through GT4 Apex-Spec on Windows (Trial Mountain, Nürburgring). This engine's own game and Metal not built.
- Files: `src/render/cinema_pass.{h,cpp}`, `src/render/shaders/cinema_aux_decal.frag`, `compile_shaders.py`.

## 2026-12-30 — Synced with upstream (car picker filters, course package pictures)

- Merged `upstream/master` (8ccf6dec, 7 commits), no conflicts. Brings filter/sort by stock figures in the creators' car picker, and course package PNGs that no longer depend on the system's zlib.
- Verified: Windows Release build; `gt3r_tests` without a disc, 0 failures, 394 skipped.
- Open: the new picker not seen on screen; online course downloads not tried.
- Files: `src/app/lobby_pickers.*`, `src/app/picker_stats.h`, `src/base/course_deflate.cc`, `cmake/Dependencies.cmake`.

## 2026-12-30 — Screenshot round: tail lamps, near-car light, dust, bonnet

- Tail lamps had only a halo unless braking, so read as off after dark. CarLampGlows::Car::running adds a glow at 0.35 of a brake lamp's. The earlier check used braking grid cars and missed this.
- Headlamp diffuse cap on nearby cars 0.03 -> 0.08 (0.03 left them near silhouettes, 0.2 blew out yellow paint).
- Dust: lamp light on a puff is exposed for the far road; rolled off at 0.12 (cinema_spray.vert). It glowed like fire.
- Red lamps on the bonnet (within 3-5 m of the camera) dimmed; effect is modest, a faint glint remains.
- Verified: stills, with brakes and dirt forced by temporary switches; engine tests 0 failures.

## 2026-12-30 — Close-range tail-lights; grain in headlamp shadows

- Grain: the random 3.5-6 m reach of shadows behind the view stippled (RT shadow rays are not smoothed over time). Fixed 5 m now. A 2x2 pattern still showed as a mesh.
- Tail-lights: a headlamp glint on the lens washed it white up close. Glint on cars within 12-32 m is capped with min(), per headlamp. Subtracting a share instead drew black holes: the glint overflows.
- Verified: stills; close range simulated by scaling headlamp distance on cars by 0.3 (temporary). RT off forced by a temporary switch: its headlamp shadows are smooth.
- Measured, 16 cars at the Nurburgring, RT off: shadows 0.22 ms GPU by day, about 0.07 at night; all passes 3.61 / 3.74 ms (RT on 4.64 / 8.39).
- Open: the S14 Silvia '93 (`s14_silvia_qs_aero_93`) has faint tail lamps of its own.

## 2026-12-30 — Night playtest fixes: wheels, shadows from behind, tail-lights, dusk jump

- White wheels without full car detail: far-level meshes draw their own tyres untextured and pre-lit; the G-buffer ignored vertex colour on cars.
- Headlamps shining with the view: cars' shadows end at 3.5-6 m on road and cars (rt shadow pass 5.09 -> 3.67 ms, 16 cars, night).
- Tail-lights: headlamp diffuse on cars within 12-32 m is capped by its brightest channel (`cinema_lighting.frag`); rear red lenses cover 85 % of what is under them (emissive blend ONE, ONE_MINUS_SRC_ALPHA).
- Dusk/dawn jump: `night_course` flipped at night share 0.5. `CinemaOptions::night` (0 to 1) now blends every reader.
- `CarLampGlows::add` takes a size factor.
- Verified: stills (Vulkan, lighting full, RT standard); `gt3r_tests` 1 failure, `join_link_hand_over` (a 5 s time limit), passing 3 of 3 alone.
- Ruled out as the dusk flicker: the steady clock (a parked car changes the same frame to frame with it frozen) and the `sun` flag.
- Not checked: Metal, RT full (reflections and GI), lighting full with RT off (headless stills can't take that path).

## 2026-12-30 — G-buffer pass recorded on a worker thread

- `CinemaPass::start_aux` / `submit_aux` (`render/record_thread.h`): the auxiliary pass is recorded into its own command buffer while `View3D::draw` records the scene, and submitted right after the scene's. `GT3R_AUX_THREAD=0` records it in line again. Off under `GT3R_GPU_PASS_TIMING` and OpenGL ES.
- The worker must not write: palette textures are uploaded on the main thread first (`GpuModel::sample_stale`) and it reads `texture_handle`. Keep `encode_aux` free of lazy state.
- Measured, visible window, unpaced, 16 cars at the Nurburgring, Vulkan: day 6.55 -> 5.43 ms a frame (3 runs each), night 6.89 -> 5.93 ms (1 run each).
- Verified: day stills differ only in the FPS counter and dust; a 20000-frame cockpit run ended cleanly; `gt3r_tests` 0 failures (394 skipped).
- Not checked: Metal, split screen, VR, window resizing mid-race.

## 2026-12-30 — Night headlamp shadow rays shared beyond 40 m; per-pass GPU timing

- `cinema_rt_shadow.comp` (Standard ray tracing): a car's two headlamps share one shadow ray for pixels 40 m or farther from the lamps; nearer pixels still trace both. Full quality unchanged.
- `lamp_reaches` now uses the same beam limits as the headlamp cookie in `cinema_lighting.frag`, so no rays go where the lamp adds nothing. The two must be kept alike.
- `GT3R_GPU_PASS_TIMING=<warm-up frames>` (`render/gpu_pass_timer.h`): logs ms per pass. It submits and waits on a fence at every pass, so it is for measuring only; off when unset.
- Measured on Windows/Vulkan, RX 9070 XT, 1920x1080, 16 cars, Nurburgring at 22:00, headless: rt shadow 9.4 -> 5.8 ms, GPU wait 12.7 -> 8.65 ms.
- Stills: 4179 of 2.07 M pixels differ by more than 4 levels from the old night still (identical builds: about 450); the sampled crop looks the same, residuals on distant treelines.
- Ruled out: sharing the ray at every distance (two soft shadow wedges became one hard one); 25 m (0.5 ms more, over twice the changed pixels); MSVC link-time optimization (no gain).
- Open: rain, other courses, moving cameras and Metal not looked at. Day races are CPU bound (about 6.5 ms: scene recording 2.4, sim 1.3, G-buffer recording 0.9, BVH update 0.4) and were not improved.

## 2026-12-29 — Night dimming before the lamps, trimmed headlamps, output dither (`claude/night-tuning`, uncommitted)

- `CinemaPassOptions::night_dim` (in `sh_info.w`): takes that share of the unlit picture away before the dynamic lights; also skips the night boost of bright scenery texels. Default 0, no change.
- Headlamps: cookie half-width 1.35 -> 1.15, gain 8.25/7.5 -> 7.0/6.4, night range 220 -> 180 m.
- `cinema_composite.frag`: +/- one step dither before the 8-bit write (every full-lighting picture, day too).
- Headers regenerated on Windows with glslang 16.6.0, spirv-cross and spirv-opt `vulkan-sdk-1.4.363.0`; unedited sources reproduced exactly first. Metal not built.

## 2026-12-29 — Headlamp curves no longer depend on ray tracing; road floor follows the road plane (`gt4r-sky-tint`)

- `cinema_lighting.frag`: headlamp cookie, falloff, road floor and road specular are the former ray-traced ones in every mode; the floor uses `dot(N_world, L)` instead of `L.y`, which had left road rising ahead dark. Headers regenerated with the pinned spirv-cross.
- Affects this engine's own game too with ray tracing off (its lamps keep their gain and get the longer curve); not built or looked at.
- Occlusion with tracing off: the existing car spheres, six at most.
- Verified only through GT4 Apex-Spec on Metal. Vulkan not run.

## 2026-12-28 — Night headlamp gain 16.5/15 -> 8.25/7.5 (`gt4r-sky-tint`, uncommitted)

- `add_car_lights`: ray traced and not. Wet-road daytime gain (4.5) and range unchanged. Judged on scripted stills at the user's window; not driven.

## 2026-12-28 — Road albedo lifted out of painted shadows (`gt4r-sky-tint`, uncommitted)

- `cinema_aux.frag`: for the road class, vertex shading is scaled up to at least 0.75 luminance in the albedo the lamps and relights read; hue kept. Affects every course, night courses included.
- Verified on the parent's stills: matches the trial at three shaded turns pixel for pixel; a daytime still is unchanged. Not timed, not driven, Vulkan not run.

## 2026-12-28 — Road floor raised for ray-traced headlamps (`gt4r-sky-tint`, uncommitted)

- `cinema_lighting.frag`: road `ndl_eff` floor under ray tracing 0.24 -> 0.55, its `smoothstep` upper edge 0.06 -> 0.012. Ray tracing off unchanged.
- Verified on the parent's stills: full matches the chosen trial pixel for pixel, RT off matches the build before. Not timed, not driven, Vulkan not run.

## 2026-12-28 — Ray tracing Full: one headlamp shadow ray per car (`gt4r-sky-tint`, uncommitted)

- `CinemaLight::twin` marks each car's second beam (`cinema_scene.cpp`); `cinema_pass.cpp` passes a `twin_mask` in Full only; `cinema_rt_shadow.comp` casts one ray to the pair's midpoint when either beam reaches the pixel (`lamp_reaches`). Standard and Shadows still trace per lamp. A pair split across bit 31/32 or the 48 cap is traced per lamp.
- Measured (parent's device test, M4 Max, 1728x972, Nurburgring 22:00, 6 cars, 3 runs each): GPU average 24.8-25.0 -> 14.8-14.9 ms, p99 31.1-31.6 -> 18.1-18.5 ms.
- Four stills before/after: 830-990 pixels of 3.7M differ by more than 4% (two identical builds differ by ~440). Not checked: motion, rain, other courses, split screen, Vulkan.

## 2026-12-28 — Longer headlamp throw (branch `gt4r-sky-tint`, uncommitted)

- Night headlamp range 130 -> 220 m (`cinema_scene.cpp`); ray-traced diffuse falloff `0.03 d^2` -> `0.01 d^2` (`cinema_lighting.frag`). Affects every night race.
- Tools: Homebrew glslang 16.7.0 and spirv-tools 1.4.370.0; spirv-cross must be `vulkan-sdk-1.4.363.0` (built from the parent's `build/_deps/spirv_cross-src` with `SPIRV_CROSS_CLI=ON`). Homebrew's 1.4.370.0 changes `size_t` to `uint` in 16 headers. With the pinned one all headers reproduced exactly before editing.
- Verified: parent build and stills. `gt3r_tests` not run; Vulkan SPIR-V regenerated but not run.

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
## 2026-12-26 — The GT4 fork is now GT4 Apex-Spec

- GT4-lux is renamed GT4 Apex-Spec; this fork stays its engine. Only the README note changed here.
- Left as written: upstream docs and comments about upstream's GT4 Revisited, the attribution strings and `GT3R_UPSTREAM`.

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
