# Handoff journal

The per-step journal of sadx-macos. **Start with [`docs/GOAL.md`](GOAL.md)**, which holds the
brief, tracks, ordered items and loop. Coding rules are in [`docs/STYLE.md`](STYLE.md) and tools
in [`docs/METHOD.md`](METHOD.md) §0. Append new entries **at the end**. Everything from the
next heading down to the 2026-10-12 sections is the historical record of the `rea` repository
era. It mentions Hopper and `SADX_AGENT_GUIDE.md`, which are retired; read it as history.

New entries are short (at most 15 lines), one per step, in plain words with spaces between
numbers and words. Since 2026-10-16 (ADR-0008) a step has one entry, not a "source" entry plus a
"verification" entry. Use this template:

```markdown
### <date> — <item from GOAL §6> (track J/R/S/V/E, gate <n> or "no gate")

* Outcome: what the user can now see (journey row + `make` command), or the debt removed
  (file, ratchet counts before → after), or what this unblocks.
* Changed: the system, functions and state in game-tier terms, plus the adapter.
* Verified: the level GOAL §7 requires for this kind of change, with counts; gate name and rc.
* Not run / unverified: skipped tests, scope limits, assumptions added.
* Next: the item a fresh agent should take.
```

Entries before 2026-10-19 are preserved in [the historical journal](history/HANDOFF-2026-10-10-to-18.md).

### 2026-10-19 — readable initialization and controlled Chaos 0 (J/R/S, gate 176)

* Outcome: fresh menus reach Chaos 0; keyboard, pad and jump pass with zero rejected draws across 3,005 frames, using explicit original-task reference mode. H/G states and images match at all 14 checkpoints.
* The quoted library initializer is now named configuration, state and services; its four alleged rectangle words are company/application/system/backup strings. Scene dispatcher is also rewritten, not relocated.
* Library: unchanged 2,400 cases / 72 outcomes / zero mismatches; 36 native callback/failure-prefix runs; three faults caught. Scene: 1,632 / zero values or boundaries / 1,344 FP flags; helpers 8,076 / zero values / 6,040 flags (partials).
* Scene old/new: 11,424 development + 10,752 holdout runs identical; three faults caught (horizontal offset needs rotated holdouts). Game-tier totals remove 479 hex literals, 189 address names and 11 address calls.
* Logo update: 5,320 pass; display: 3,936 / zero values / 1,902 flags (partial). Assets-only native visual is a direct-entry fixture, not N1 or pixel parity. New line-list CPU/GPU checks and deliberate topology fault pass.
* CompareStringA unblocks new-save creation; camera/profile telemetry, isolated overlays and prompt failure reporting support unattended checks. Station Square passes movement/jump/pad/camera checks.
* Gate 176 exit 0: 170 native programs / 70 Python tests; R1–R4 pass. First gate exit 2 was a remaining legacy test include/link; assertions unchanged. Temporary task tracing was removed before the final build.
* Limits: Chaos run is guest-reference, 9.71 host FPS with configured 63; no boss defeat, Emerald Coast goal, audio/Windows parity or native boot. Full standalone oracle suite and separate make m1 skipped; nine known oracle failures remain.
* Next: qualify the pinned Input mod CRT RumbleTimer ownership bridge, then rerun Chaos with the default native task adapter. Research and bounded evidence: RESEARCH-breakthrough-2026-10-19.md and production-integration-20261019.

### 2026-10-19 — default task ownership through Chaos 0 (J, gate 177)

* Outcome: fresh menus reach controllable Sonic against Chaos 0 with the default native task adapter. Nine checks pass; all 14 states and PNG hashes exactly match the explicit original-task reference.
* Fixed: the pinned Input mod owns a CRT RumbleTimer in task +0x28, not arena force work. Its scoped adapter sidecar preserves the pointer and requires the real destructor to clear it before arena cleanup; unknown external work still stops.
* Actual-DLL test covers creation, six dispatches, deferred deletion, CRT free, complete arena bytes, slot reuse and repeated pool initialization. Three ownership negatives and all 12 existing task-corpus mutants are caught.
* Full 3,005-frame Chaos route has zero stops/rejected draws; keyboard/pad actions are locomotion, jump is airborne (damage cannot pass). Live CCEF/EHCF/Skipma/63 FPS configuration is checked.
* Gate 177 exit 0: 171 native programs / 70 Python tests; R1–R4 pass. Report source/artifact identities and gameplay evidence are under production-integration-20261019.
* Limits: guest-reference game, not native product; measured 4.72 host FPS during the concurrent gate, not real-time 63 FPS. No boss defeat, Emerald Coast goal, audio or Windows parity claim. Full standalone oracles and separate make m1 skipped; nine prior oracle failures remain.
* Next: complete a native session closure and profile guest/task-transfer costs; continue whole-module readability work under unchanged judges. Do not regress into address-call wrappers or per-constant steps.

### 2026-10-20 — native Start/logo session and platform delivery (N1/R, gate 178)

* Native app now executes Start → LogoInit → both logos/fades → Movie from imported resources; all 16 checkpoints through frame 388 match reference state and complete image bytes. SEGA/Sonic Team images inspected. Movie/title/story remain open; this is not the full requested route.
* Recovered bootstrap, profile save defaults/CRC, PVR drawing, camera and immediate device composition have actual session callers. Native target links no guest/loader/Unicorn or original DLL; imported action graph owns source-exact Sonic entries 100/101. Packed16 texture normalization stays float until GPU sampling.
* Startup 1,338, save 1,029, bootstrap 418 and game-mode 24,000 cases match; holdouts 1,362/1,053/1,186 match. PVR 3,957 and depth 4,000 have zero values mismatched but 1,932/3,879 FP flags (partials); native view 3,000 primary + 3,000 seeded matches unchanged judge. Startup/save/bootstrap/PVR/view faults caught; fresh independent reviews resolved store ordering, unsigned dimensions and shared menu-owner alias.
* Physical Switch 2 Pro USB buttons/sticks/triggers/reconnect qualify through pinned native SDL3/libusb; user confirmed rumble. Exact raw-axis conversion, virtual SDL polling/reconnect and HLE motor delivery pass. Physical captures precede later polling/build revisions; those revisions have automated coverage.
* Native AudioQueue delivered effect 90,112 frames and music/voice 135,168 frames with zero device errors; platform output only, not recovered game sound scheduling. Tests cover callback-safe failure cleanup.
* Reference normal inputs defeated Chaos 0 and entered/played Emerald Coast. Inactive source DestroyTask no-op fixes death retry; boss telemetry is read-only. Replay files preserve inputs; new extended replay determinism and Emerald Coast goal remain open. Later train/boss/stone/Windy Valley unverified.
* Gate first attempt exit 2: new service declarations changed a fingerprinted scalar-state header. Moved services to their own header; original state header and its unchanged fingerprint check now pass. Gate 178 exit 0: 182 native programs, 81 Python tests and R1–R4 pass. STATUS refreshed. Full standalone oracles/m1 skipped; aggregate verdict still exit 2 with nine existing failures.
* Next: integrate staged native movie decoder (full real intro completed), recovered movie control/fade, immediate Sprite2D, then real title tasks/resources. Isolated stages: /private/tmp/sadx-movie-stage, /private/tmp/sadx-movie-game-stage, /private/tmp/sadx-sprite-stage. Preserve worker ownership; no game assets/binaries committed, no push.

### 2026-10-20 — native movie build preparation and startup reports (judge, gate 179)

* Refreshed seven verified startup oracle summaries after source commit 640522f; game-mode source identities now include the separated native service header. Existing cases/comparisons unchanged; 24,000 game-mode cases still match.
* Declared Apple movie frameworks, qualification target and next native movie source closure. New movie sources remain staged outside the repository until this judge commit; no movie/title implementation claim from this step.
* Gate 179 exit 0: 182 native programs, 81 Python tests, R1–R4 pass. STATUS refreshed; PVR/depth partials and nine existing failures retained. Next: integrate staged movie/platform/immediate-rendering callers and native input, then post-intro cleanup/title. No push.

### 2026-10-20 — native intro, input and immediate rendering (integration; gate pending)

* Real native Start/logos now enter the original movie loop. Normal Enter input skips it;
  a separate full intro decodes 3,233 frames and submits 4,761,600 audio frames with
  9,269,451 nonzero samples, 4,647 completed AudioQueue buffers and zero device errors.
  Both release movie textures/media and exit 1 at explicit `clear_game`; title/story remain open.
  Full-run sampled peak RSS 214,320 KiB, ending 64,320 KiB. Images inspected; no gameplay FPS claim.
* Native Input runs pinned key/config normalization, OnInput, GetControllers and soft reset;
  service callbacks consume actual session mode and input. Card result is a separate owner
  from save phase. Native sprite UVs, clipping cache, retained vertices, fades and nested
  frame counters preserve source ordering. Source movie padding is undefined; native clears it.
* Startup still matches all 16 complete images/states. Movie control 756 and fade 2,936
  match; geometry 768/192 flags, timing 688/652 flags, sprite 1,927/1,920 flags and clip
  3,000/1,251 flags have zero value mismatches but remain partial. Native Input covers
  3,292 polls, 2,019 config cases, 567 composed frames and 256 reset cases with zero value
  mismatches and explicit FP partials. Game-mode 24,000 and bootstrap 418 still match.
  Six movie, six rendering and ten input mutants detected; fresh reviews resolved input
  casts/DTO boundaries and found no remaining confirmed integration defect.
* Independent clean ARM64 build with nonexistent original/Unicorn paths exits 0; no
  loader/guest/HLE/Unicorn linkage or original PE files in its build tree. That executable
  displays SEGA (exit 0), then plays/skips the intro to the same `clear_game` stop (exit 1).
  Evidence: `production-integration-20261020/native-movie-{integration,production-closure}.json`.
* Full gate attempt exits 2 on stale tracked Input source-data fingerprints, not an altered
  comparison. Raw initialization/constants checks are rerun; source-first commit followed
  by a separate report/judge refresh is required by JUDGE.md. No successful gate recorded
  for this source step yet. Existing nine oracle failures remain; full oracle sweep/m1 skipped.
* Next: finish the report-refresh gate, then integrate staged Clear/Reset, save loading and
  audio ownership with native screen setup. Private stages: `sadx-cleanup-stage`,
  `sadx-audio-cleanup-stage`, `sadx-game-view-stage` under `/private/tmp`. Screen setup
  matches the unchanged 500-case judge (291 FP partials); it is not integrated yet.
  Reference worker continues Emerald Coast from normal retries. Full persistent goal active;
  no assets/binaries committed, no push.

### 2026-10-20 — native movie report refresh (judge, gate 180)

* Source commit ba931d7 is now covered by gate 180: actual exit 0, 186 native programs,
  92 Python tests and R1–R4 reference journeys pass. Native intro/skip evidence remains
  separate and still ends at `clear_game`; no native title/story completion claim.
* Refreshed 12 source-verified reports. The coefficient isolation checker also needed the
  newly separated `engine/controller_values.hpp` in its copied/hash-checked include closure:
  before exit 1 on undeclared include; after pass, unchanged seven source words match.
  Input initialization still compares all 1,869 bytes. Eleven judge regression tests pass.
* Aggregate oracle verdict exits 2; existing nine failures and all FP partials remain
  explicit. Full standalone oracle sweep/m1 skipped. No tolerances, cases or expected values
  were changed. Next: integrate staged cleanup/save/audio/queue/screen owners and continue
  through title initialization. No push.

### 2026-10-20 — Bound reference observer draw history (track E, full gate exit 0)

* Outcome: preserved the live normal-input Emerald Coast route while reducing observer footprint from 9.2 GB to 1.7 GB.
* Changed: interactive reference sessions disable legacy whole-session draw capture; current frame rendering and default differential capture remain intact.
* Verified: regression fails before the fix (2,001 retained draws, exit 134), passes after it (one explicitly captured draw, 2,001 presents); graphics frame regression passes. Fresh independent review found no blocker.
* Live recovery: retired 2,761,642 historical draws using a separately reviewed development-only helper; same-frame state and PNG remained byte identical; 30 normal frames later history was empty and footprint was 1.7 GB.
* Gate: make -j10 gate with pinned private CMake exited 0; 187 native programs, 92 Python tests, four reference journeys passed. Four earlier isolated-checkout attempts exited 2 because tool/asset/corpus inputs were absent; complete input preflight and exact fixture reruns resolved them.
* Limits: no gameplay performance claim; native title WIP was excluded from this isolated gate. Native connected story remains incomplete.
* Next: integrate native title input and actual music playback, then continue the normal-input story route.

## 2026-10-20 — Native title dependency integration in progress (no new gate yet)

The real assets-only application follows normal Enter at frame500 through Movie,
Clear, Reset and save preparation into TitleInit. Latest completed run
`build/native-title-lighting-journey.log` exits1 at
`native_regular_object_texture_loading`, after the real title initializer loaded
four effective-profile sound banks (91 decoded samples,11 open attempts) and ran
native stage lighting and camera setup. Its movie delivered78848 frames,
94266 nonzero sample values,74 completed buffers,error0. The inspected frame501
is black; this is NOT visible Title/N2 or native gameplay. Earlier bank-only run
stopped at stage lighting. No new full gate has been run; gate180 remains last pass.

Current source is uncommitted integration, with independent owners active. Root
owns App/Session/Display/TitleScene composition and shared builds. `native_title`
owns title core/factories/probes/imported menu data; `native_logo` finished task
rendering+lighting and now owns effective regular texture wrappers/importer;
`story_route` owns the durable reference continuation. Do not overwrite their files.
Task/display and lighting handoffs: `/private/tmp/sadx-task-display-handoff.txt`,
`/private/tmp/sadx-stage-lighting-handoff.txt`. Fresh Sol6.1 medium review
`review_title_dependencies` found no defect in task/lighting/camera and independently
compared all36960 imported/native lighting bytes with the original image.

Task display:236 dev/556 holdout zero mismatches,6 mutants killed; old lifecycle19
and work16 sequence judges pass unchanged. Lighting:704 dev/1408 holdout zero,
7 mutants killed. Camera SetViewAngle:2379 dev/2379 holdout zero,4 mutants killed
(`/private/tmp/sadx-camera-view-mutants/summary.json`). Frame counter scalar source
and native code were added by title worker; root wires outer-loop start before
input and completion scalars before presentation. Nested movie WaitVSync is a
separate entry and does not perform those scalar stores.

Important recovered facts: stage lighting table entry255 starts zero; first source
sentinel is174, and InitDefaultStageLight writes255's sentinel later. Palette255
already contains FF. Cocoa decimal parsing can change the intermediate binary64
number, but native binary32 conversion matches all source bits (unit
`native_lighting_assets`, source hashes from importer). SetViewAngle437240 is NOT
just njSetPerspective402ed0; it has signed camera-type28..30 interpolation and a
post-call owner reload. Effective language comes from the selected loader JSON
profile, not sonicDX.ini. Current imported selection gives text1/voice1.

Regular texture dependency must implement active loader LoadPVM_r at421180 and
njLoadTexture_Wrapper_r at4228e0. The original wrapper is not the production rule.
The loader can expand a target list or repeat its final loaded entry; no strict
archive-count equality. It sets canonical LoadingFile/resync before backend load.
Root exposed LogoRenderer::load_pvm_archive as a raw asset backend only; worker
owns the semantic wrapper. Apply the same wrapper to the original logo caller
when ready, preserving the previously exact16 screenshots.

Build preparation commits since gate180:1e14116,3231ca2,479dd27,7c96922,773ddcc.
They are explicit native dependency/judge preparations, not additional gate passes.
The camera build preparation first used a wrong unittest pattern (0 tests); the
correct test_judge.py was subsequently run and all11 passed. New test rows and
one explicit native screen probe rule are being added with the additions-only
judge procedure. Original judges/tolerances/cases remain unchanged.

### 2026-10-20 — native title constructors, task callbacks and caller composition (worker)

* Actual fresh-title sequence now has all thirteen native factories, typed auxiliary work and
  real scheduler callbacks in native_title_scene/native_title_tasks. Source inactive exec/display
  guards preserve CharacterSelect aliases, unconditional option animations and Puti first-exec
  MAlloc/callback stores; active unrecovered branches fail explicitly. Dialog preserves genuinely
  indeterminate allocation counters with semantic optionals. Mode-resource caller506010 and title
  fade/color helpers are composed; next resource stop is actual menu texture ID18 acquisition.
* Standalone repository C++17/Werror builds and unit pass;15 importer tests pass. Original-instruction
  dev/holdout: factories2268/2816 PASS; inactive exec/display/Puti3753/4301 PASS. Main21372/21920,
  dialog2652/3200 and resource/color3810/4358 compare every value exactly but remain FP partials
  (271/282,667/753 and1277/1514 flag differences respectively). Prior32 mutations and18 new
  mutations caught, plus earlier three frame-counter mutations. Standard frame-counter CLI2004 PASS.
* Engine DeleteAllObjects40b730 preserves ascending list order, exec-null survivors and recycled
  saved-next slots:244/305 compared cases match;6/9 individually listed reentrant-destructor/source
  free-list paths remain unverified. Unchanged display236 and lifecycle19-sequence judges pass.
  Readability/global owners pass; profile check0UNHANDLED/0undetermined. No shared make/full gate,
  live title image, independent review or complete title/story claim from this worker. Parent owns
  final integration/review. Evidence: ignored native-menu-family/native-menu-callback/title-support
  dossiers; private /private/tmp/sadx-title-menu-stage/*-final-{dev,holdout}.json and mutation reports.
  No original assets/binaries committed; no push.

### 2026-10-20 — title review fix: Puti task-owned work

* Fresh review found that a second Puti task reused scene-cached work and skipped its own
  auxiliary allocation/callback stores. Removed that cache; source update_puti now reads and
  publishes only the current task's typed auxiliary work. Scene passes the task directly.
* Regression runs two actual source-pool tasks through scheduler callbacks while retaining and
  poisoning the first work: two distinct16-byte allocations and callback installations, then
  both tasks reuse their own work. Unit and strict C++17 runtime compilation pass; unchanged
  inactive original oracle3753/4301 dev/holdout passes. A stale-cache mutant fails the new
  repeat-task assertion. Readability0 regressions. Reviewer recheck pending; background unstarted.

### 2026-10-20 — native title background and scaled PVR caller (worker)

* Full original50e470 background now draws clouds/water, sliding logo, lettering and blinking
  prompt through native433f80 scaled PVR quads. Scene binds canonical menu texture lists,
  material/color state and Display scale/tick owners. Importer preserves nine layout floats
  with inverse-checked binary32 words. Original-PC work+34 is now float cloud_offset; the
  existing title judge retains its raw words. Corrected runtime adva counter binding to
  Session.title_logic_ticks_3b11184; cleanup reset_work_3b11190 remains a separate owner.
* Private strict C++17 builds/unit and17 importer tests pass. Original-instruction dev/holdout
  compare every value exactly: background2125/2673, scaled3291/3839, composed background→real
  color/material→scaled vertices437/649, unchanged title21372/21920, unchanged PVR3957.
  These are FP partials, not full passes: respective flag differences1112/1444,2764/3184,
  437/649,270/282 and1932. Composed tests include inherited colors and odd texture dimensions;
  texture lookup/final submission remain receipt seams, with no GPU/pixel-image claim.
* All15 background/scaled/base mutations and prior32 title mutations are caught. Source
  evidence: native-title-pvr-scaled-texture dossier ev_32f5e382a25fc601720bdcf85a82d272de240aaa12076e96b1db5c93167b218a;
  full background PEImage continuation through51011c, since Ghidra falsely truncates at the
  texture setter. Reports/mutants live in /private/tmp/sadx-title-menu-stage. Parent owns
  profile registry update for GVR43434a byte38→00 (native alpha1), symbol integration, fresh
  review, full gate and actual title image. No shared make/gate or live image claimed here;
  source LoadLevelSounds and then Title input/music remain required connected boundaries.

### 2026-10-20 — connected native title input and transition (worker)

* Actual title control50e300 now initializes timing/save-menu state, starts music once per
  task, waits150ticks, checks Escape/Start and follows signed demo timeout/music-state rules.
  Original-PC work+2c is a scalar music_started sentinel, replacing the misleading camera
  handle; existing probe raw inputs/results are preserved. Scene borrows canonical save,
  exit, input, texture-ready and configured-audio owners. Real music request/manager tasks
  compose the other worker's music core, with source levels/callbacks/CAlloc8 and canonical
  media state. Voice-file playback remains an explicit boundary when actually requested.
* Mode transition505b40 stops menu music before setting sequence.waiting=1 and waiting_mode.
  An initial semantic-field mismatch (fade_out versus waiting) was caught during composition
  inspection and fixed; new original comparison also executes actual sequence505c20 to prove
  its nine-ticks-remaining state after the first update. Per-task unit uses two actual source
  pool handles and verifies one music request each, with sentinel published before the call.
* New original-instruction dev5589/holdout6137 PASS;17 new input/transition mutations and
  prior32 title mutations caught. Strict private C++17/Werror unit/runtime compilation pass;
  unchanged old title judge21372/21920 values match (FP flags remain partial). Profile0
  UNHANDLED/0undetermined, readability0 regressions, layers0 violations, owners0duplicates.
  Evidence: native-menu-callback-50e300 ev_5ed243f8385424e716e14920a702d73eefe6de9ab3eb219356ba34515ee45d13;
  native-title-common-mode-procedure ev_570d8ddd20295f092b909dc8a3ac3ea6e732838ab0e4bc80b3f51e67234fb07d.
  Private reports: /private/tmp/sadx-title-menu-stage/title-input-{dev,holdout}.json and
  title-{input,transition}-mutants.json. Next Start-specific boundary505810 is confirmed
  dsPlay_oneshot423d70(2,0,0,0), still explicit native_title_confirm_sound. No shared build,
  full gate or live image claim from this worker; parent owns fresh review and actual run.

### 2026-10-20 — native task owner cleared inside destructor

* Actual Start transition crashed in TaskScheduler::destroy_task after the music destructor
  cleared the canonical TaskHandle passed by reference. The source passes its task pointer by
  value. Scheduler now pins that pointer value at entry, covering every caller without a
  music-only workaround. New task_callback_lifetime regression clears or replaces the same
  caller owner, checks four arena-work releases and auxiliary-native release order: old source
  rc139, fixed source rc0. Unchanged lifecycle19-sequence/display236/delete244 original judges
  match; existing source-reentrant exclusions remain. Parent owns actual rebuilt Start run.
* New title-input reentry vectors mutate live buttons/menu-ready/BGM during keyboard/readiness
  callbacks: original5877/6425 dev/holdout PASS, three cached-owner mutants caught. Existing
  vectors/expectations retained; no existing registered judge edited. Prior title FP dev count
  corrected to270 in the background handoff. Sound server/confirmation recovery continues.

### 2026-10-20 — connected confirmation sound and native sound server (worker)

* Title confirmation505810 now queues actual dsPlay_oneshot423d70 through native channel
  search423d10. New semantic sound_effects module consumes canonical SoundInitialState,
  bank identities and positional-task owners through real dsSoundServer4250d0. Includes
  exact overlap/boss-bank/sample-name selection, record expiry, parameter conversion and
  explicit resource/3D/distance/voice callees. Existing address-shaped sound_manager reference
  remains unchanged readability debt. Parent binds the real LoadPCM→volume→Play backend;
  load does not start playback. New imported bank thresholds and raw-WAV loop metadata are
  typed data, with source-byte/hash/inverse and new-record zero-fill validation.
* Private strict C++17/Werror builds/unit pass; importer11 tests and actual importer→Cocoa
  roundtrip pass. Original dev/holdout: requests2580/3128 PASS; server2084/2468 PASS (real
  overlap, boss-bank, sample lookup and composed confirmation entry). Volume/pan/pitch2440/
  3488 every value matches but x87 flags remain partial553/920. WAV parser506 PASS includes
  203 actual imported payloads; three policy mutations and fifteen queue/server/parameter
  mutations caught. Unchanged legacy sound-manager956, lifecycle19 sequences, display236
  and delete244 compare exactly, retaining previously documented reentrant exclusions.
* Scope: final PCM, distance, 3D/positional and voice operations in the server judge are traced
  resource receipts. LoadPCM's source guard/order matters: initialized→parse/validate nonzero
  data→close parser→resolve loopflag2 from sampler metadata→publish loop mode→StopPCM→create
  buffer, then the caller sets volume and PlayPCM starts it. Failed parsing must not invent a
  replacement buffer. Source volume0 maps−1280 hundredths dB; pitch is integer Hz despite SDK
  float prototype. Original WAV endpoints left uninitialized remain JSONnull when loopcount0.
* Parent's rebuilt actual Start run no longer crashes, loads/plays one real SFX with nonzero
  output/deviceerror0 and reaches next explicit native_file_select_initialization at frame759.
  This worker did not run a shared build/full gate or claim Windows/native PCM equivalence.
  Fresh SFX/platform review pending. Evidence native-title-one-shot-sound ev_c4824c5ceaff1a9d576aec5168f28de07ed1fefd6030677d1dc8f3e16c9c2d49;
  native-title-sound-server ev_e8ee66ebba02a616ae72d1d63e2a9be0c54b890f4452b0f452ab77854a6a7400;
  native-sfx-wave-read-format ev_cf81429602776b261e8442439b49b0eb5c3291ec2ae13e9d539fea26baa4a1ba.
  Reports/mutants: /private/tmp/sadx-title-menu-stage/sound-*.json. Profile0UNHANDLED/
  0undetermined; readability0 regressions/layers0 violations. Parent owns423d10 symbol override,
  new judge/unit registration, final integration/review and live journey reporting. No push.

### 2026-10-20 — Native title and audible Start transition (track J/R/E, full gate exit 0)

* Outcome: the assets-only native app now runs Start → logos → real movie/normal Enter skip → full Sonic title, plays imported title music, and accepts normal Enter with real confirmation SFX. It stops at `native_file_select_initialization` (frame 759); no native gameplay claim.
* Connected: canonical cleanup/texture lifetimes, regular/menu resources, title tasks/background/input, task display/camera/lighting, frame counters, level banks, music and the per-frame sound server. A destructor clearing its own caller handle exposed a real crash; scheduler entry now retains the task, with old-source red exit 139 / fixed green regression.
* Images/state: 16 startup checkpoints exactly match reference pixels and state; the full title matches every pixel at global timer 240 (native 740/reference 742). The two-present movie-skip offset remains an explicit limit. Final snapshots report 432 live texture slots and released movie resources.
* Audio: actual title music and confirmation buffers delivered nonzero samples without device errors. Full imported 579,584-frame title stream also passed mute/resume, EOF and restart; PCM load-without-play, failure preservation, disabled guard and source timer expiry were checked. Advanced variable-rate/sampler/3D/voice branches still stop explicitly.
* Verified: `make -j10 gate build/sadx-native NATIVE_CONTROLLER_CMAKE=…` exited 0: 211 native programs, 172 Python tests, four reference journeys. Thirty-six targeted oracle commands all matched compared values; three exited 1 for recorded FP flags. FP partials and wider existing failures are unresolved, not promoted to pass. Fresh independent reviews covered the recovered clusters and runtime sound/task ownership.
* Production separation: a clean source-only checkout built without original EXE/DLLs or prebuilt game objects, then ran against imported assets and reproduced the exact title. First isolated build exited 2 for absent CMake; supplied pinned native CMake resolved it. See `native-title-production-closure.json`, `native-title-connected.json`, `native-title-oracle-exits.json` and `native-title-integration-gate.json`.
* Memory: reference observer remains 1.8 GB after 1,027 more normal frames following the 9.2 GB diagnostic-history recovery; the connected Emerald Coast replay survives. Reference progress remains distinct from native.
* Next: integrate reviewed private menu resource cleanup; native file-select initializer/save-list codec and menu voice recovery are staged privately. Preserve the canonical `list_data_` owner during its typed migration; use real save enumeration and prefix reads. Native Chaos 0 through Windy Valley, relevant voice playback, gameplay 63 FPS and full acceptance remain open.

### 2026-10-20 — Native FileSelect initialization, save resources and task phases (private proof; integration pending)

* Outcome: new readable file_select/save_file_list/menu_voice/font_native modules are landed for the real frame759 caller. Parent owns runtime composition and gate; no new visible FileSelect or gameplay claim. Full5053f0 phase dispatch now invokes actual initialization/fade/release seams; active503600 controls and display remain explicit next boundaries.
* Fidelity: original505320 init2364dev/2964holdout;505050 discovery348/604;421de0 selected load368/752;voice4888/5788; font load/copy/release1368/1968;504ed0 reverse-tail free101cases. Zero compared mismatches. Full5053f0 update2636/3436 values exact but1119/1463 FP-flag partials (oracle exit1), not pass. Twenty-three targeted mutants detected; save codec2048random inverse cases plus two actual saved files; repeat voice-task unit and five importer tests pass. Strict C++17/private builds only, no shared gate run.
* Source: count preserves provider order and actual FILETIME; partial fread publishes live bytes before filtering. First MAlloc list sentinel retains unknown name/time. Selected save reads BYTE3b290d8 (MOVZX DI), distinct menu.selected_file; fallback borrows bootstrap.save_name. Free walks tail-first, excludes sentinel filename, then clears canonical list. Importers emit pointer-free ASCII metadata and Sonic nine-request voice row; unsupported rows fail explicitly. Profile0unhandled/0undetermined overlaps; readability0 regressions/layers0 violations/global owners0 duplicates.
* Evidence: inventory-raw native-file-select-{initialize,find-save-files,load-selected-save,menu-voice-*,font-*}; validfull5053f0 minimal dossier ev_f24b3fae4b307b072810447b3cca9381161aa230a542e9bfec86362f2e4c2024; fontrelease420a30 ev_dab9eb0f6e058cffdee3ae0de1b0188136cb078aae794651b82288f67f02c8dd.504ed0 Ghidra analyze timed out650s; exact original instructions judged directly. Private final fingerprints/reports/mutants: /private/tmp/sadx-file-select-stage/final-proof and *mutants.json. Native_logo owns valid503600/display recovery runner; no concurrent writer from this worker. Fresh review/parent registrations, full gate and actual journey remain required; no push.

### 2026-10-21 — FileSelect normal controls and readable phase arithmetic (integration/review pending)

* Outcome: landed new file_select_controls startup/selection/navigation/cancel paths for503600, reusing native cursor animation, Ninja cosine/color interpolation and existing save/audio seams. Other dialog stages report their actual stage boundary after the source common animation; no full dialog/visible FileSelect claim yet. Parent binds real queue cues1/3 and canonical runtime fields.
* Source proof:2438dev/3538holdout values exact,938/1370FP-flag partials (exit1). All12mutants fail values on the unchanged full dev corpus; the directed-only subset did not catch the previous-mode guard mutant, so the same full dev corpus was used without changing cases. Repeat-frame startup→navigation/load→OptionSelect cancel guard→cancel transition unit passes. Sourcepreviousmode7 is OptionSelect, not TrialActSelect; the first development run caught this incorrect label and code was corrected, without judge changes.
* Readability fix: game fade arithmetic now uses existing CPU fidelity::ExactFloat integer/multiply_double/rounded/compare helpers, preserving the double0.05 operation width and retained comparison. Unchangedphase2636dev/3436holdout values and1119/1463FPpartials remain; samefivephase mutants detected. Machine-code library hash is unchanged. No low-level X87Context arithmetic remains in file_select game code. Readability0 regressions/layers0/global-owner duplicates0; profile0unhandled overlaps.
* Evidence/API: validnative-file-select-minimal-503600 dossier; newfirst-visible/card/displayed-save borrows preserve16-bit wrapping and byte widths. Source3b291b8 and3b291b3 initial bytes both loaderBSS00, with no existing native owner found; parent owns new neutral session fields. Finalproofs and controls-mutants.json remain /private/tmp/sadx-file-select-stage. No shared builds/gate/commit/push. Independent review pending; next source requests5057b0→432db0/432550 dossiers recovered, no dialog implementation started while peer display review proceeds.

* Counter composition correction (2026-10-21): FileSelect phase/control now borrow unsigned secondary_loop_count_3b1118c, signed only at source FILD. ModeState.pending_logic_ticks owns3b1117c render inhibition; the former runtime binding kept fade0 and showed only font. Root corrected it and actual native1100 fullFileSelect was independently inspected; Down/Up changes realsave data, confirm stops explicitly atdialog request. Sameunchangedphase/control dev+holdouts and5+12mutants rerun, values exact with recordedFPpartials. State.elapsed_ticks is3b11180; previous_loop_starting is3b11194; noTitleTiming ownerchange needed. Rootdisplay View.tutorial_variant also corrected fromwrongflow.title_mode3abdcfc toactualflow.tutorial_variant3b2a2fa. Evidence native-file-select-connected.json; broaderfreshintegrationreview pending.

### 2026-10-21 — Connected native FileSelect and delivered menu voice (tracks J/R/E, full gate exit 0)

* Outcome: native boot/title → normal Enter → full FileSelect; Down/Up load the two real saves and return, with option music, menu voice and navigation SFX. Normal confirmation stops at `native_file_select_dialog_request`; no native gameplay claim.
* Connected readable save-list/codec, font, menu voice/playback, texture cleanup, full FileSelect drawing/control and real filesystem/calendar services. First-launch copies use fresh inodes and exclusive publication; existing native saves remain intact. Production executes compiled code and imported assets.
* Critical owner corrections: draw-disable is `timing.pending_logic_ticks` (3b1117c), logic count is `secondary_loop_count_` (3b1118c); display selection borrows card byte D8; variant borrows `flow.tutorial_variant`; persistent story flags are `bootstrap.sequence_variables` (3b18808), not `event_work` (3b18408). Source serialization and an actual gray-icon regression exposed the last mismatch.
* Images: new original-reference panel hash was red by 17,919 channel bytes before that correction, then the entire 322×362 panel matched exactly. Whole-image differences remain explicitly reported (provider order/dates/cursor). Title still matches native 740/reference 742 at timer 240; the two-present movie offset is unresolved. Current PNG inspected at `build/native-file-select-story-flags-fixed/captures/950.png`.
* Native journey `tools/journey/check_native_file_select.py` passes normal inputs, save hashes, stable texture ownership and actual nonzero music/voice/SFX buffers with device errors 0. A source-only export built without original EXE/DLLs or prebuilt game objects; all six captures match the main native build and its source panel check passes.
* Verified: gate exit 0, 222 native programs, 210 Python tests, four reference journeys. Prior attempts exited 2 for missing profile tracking and an obsolete one-clip fixture; separate evidenced judge commits register the already implemented patches and retain/expand music checks (four malformed cases → eight, duplicate-validator mutant caught). Fresh independent review covered integration and corrected array ownership.
* Fidelity: initialization/save/font/voice/cleanup values match their source judges; phase/control/display/primitives retain FP partials. Colored strips match all 884 dev/1,884 holdout normal cases, with five mutants caught; two raw CW119 Unicorn divergences stay FAIL, not partial/pass. Native unmasked status flags remain unqualified. Existing broader oracle failures remain.
* Evidence: `reference/production-integration-20261021/native-file-select-*`; source-only directory `/private/tmp/sadx-native-file-select-closure-aw5tp91j`. General UI scaling and native story/gameplay/63 FPS remain open. Native-module probes and raw reports were run; tracked oracle summaries follow in a separate judge commit.
* Next: integrate independently reviewed dialog core from `/private/tmp/sadx-menu-dialog-stage` only after real Caption ownership/composition. Worker `native_title` owns private work. Apply its small DialogParameters extension, not its old whole title header. Caption timer/buffer need whole legacy-owner migration; borrow Display's existing registered texture-list count (3b0e334), never add another native scalar.
* Reference continues separately: live observer/driver 68216/68215, Emerald Coast act 1 second checkpoint 21052 and tower climb 22402; no train/Egg Hornet/Wind Stone/Windy Valley proof. Its footprint is still 1.8 GB after 6,006 more frames with bounded draw history. The complete session goal remains active; nothing after the requested push of 1c864be has been pushed.

### 2026-10-21 — Native save confirmation, cancel and reentry (full gate exit 0)

* Visible: normal Enter opens the actual OK/Cancel/Delete popup; OK publishes the selected real SaveName and reaches explicit `native_main_menu_initialization`. Cancel → FileSelect → title → Enter → FileSelect reentry is enforced by the protected 1,850-frame journey. Original 1,100-frame assertions and exact source saved-story panel comparison remain. No MainMenu/character-selection/gameplay claim yet.
* Integrated independently reviewed dialog/Caption core, whole Caption and SaveName ownership migrations, one named FileSelect control dispatcher, all 81 menu-voice entries and 162 actual JP/US clips. Active SaveName3b290dc remains distinct from fallback3b290d0; actual confirmation records name02/fallbacknull/restored Sonic voice cursor1. Reentry delivers four music, two voice and nine SFX events, with nonzero device samples and no device errors; 118 real caption allocations/waits/frees balance, with 477 resident texture slots.
* Full gate `build/native-dialog-gate-fixed.log` exited0:228 native programs,232 Python tests(one existing filesystem skip),four reference journeys and required native journey. First attempt exited2 for duplicate new audio test registration; original audio-gain test restored byte-identically and distinct audio-balance target registered in separate evidenced judge commit aeb6e05. Canonical dialog/Caption/thread/owner/save/control/display source judges and holdouts rerun; FP partials stay partial, including a zero-exit display oracle. Six new dispatcher/confirmation mutations all cause value failures; prior 22 core and18 ownership/thread mutations retained.
* Source-only export `/private/tmp/sadx-native-dialog-closure-nplaw0hj` builds and runs the protected journey with exit0, without exported EXE/DLL/game assets or prebuilt game objects. All11 captures match main byte-for-byte. Initial export omitted Make's test-generator prerequisites and exited2 before compilation; corrected export includes source harnesses. Limits and actual statuses are in `reference/production-integration-20261021/native-dialog-{connected,production-closure,integration-gate}.json`.
* User listening balance is optional, live at500ms, with unity defaults and `--original-mix` bypass. Latest feedback lowered local narration3→2 and raised effects15→22%; music remains5%. The fresh source-only application records and delivers these gains. Source attenuation and queue timing are unchanged.
* Next actual caller: integrate reviewed MainMenu core `/private/tmp/sadx-native-main-character-stage/core-main-menu-packet/packet.json`, source style4 shared square helpers, dialog definitions2/3/4/content callbacks, real eligibility/language predicates and music request1→clip101. Fresh save requires reviewed `/private/tmp/sadx-save-frame-stage/final-packet.json`, saving-text/font/upload `/private/tmp/sadx-saving-message-stage/frozen-saving-message-packet.json` and late-sprite/queue `/private/tmp/sadx-message-queue-stage/final-packet.json`; all still private. Preserve canonical save phase=`flow.save_phase`3b291a4, ready3b291ad, pause3b28114; message arena is actual0x88000 queue storage. Active loader404660 requires real UIScale-inactive qualification, no unconditional fallback.
* Source CharacterSelect needs actual DLL action/EXEmotion resources, all seven player factories, event animations and camera; exact dependencies are in the MainMenu bounded-extension packet. No placeholder 3D or manufactured story flags. Observer68216/driver68215 remain alive frozen at reference EC act1 third checkpoint23255,33 rings; reference-only. Native Chaos0→WindyValley, fresh-save persistence and measured gameplay63FPS remain open; persistent goal stays active. Last authorized push was1a8261f; no further push. Preserve unrelated two untracked Ghidra request JSONs.

### 2026-10-21 — Native MainMenu connected, full gate0, freshsave/CharacterSelectnext

* Actual native normal save confirmation now reaches the full MainMenu, with source19/20textures, style4 square dialogs2/3/4, real trial/mission/optional predicates, language getters and music101. NormalDown/Cancel→Title→Enter→MainMenu reentry runs1850frames exit0; allsource callers/resources bound. AdventureEnter1350 reaches explicit `native_character_select_initialization` at1381; nocharacterselect/gameplayclaim.
* SourceRootHEADb196129: separate judge commits67e9dd1(newsourcejudges/build/legacy2musicfixture),52099b6(required+protectedMainMenujourney),b196129(genuinequick-openjudgecorrection). Main implementation is the separatelyverifiedportfollowingthosejudgecommits. Fullgatebuild/native-main-menu-gate.log exited0:236nativeprograms,245Pythontests(oneexistingfilesystemskip),4referencejourneys,requirednativeFileSelect1850+MainMenu1850. Reportnative-main-menu-integration-gate.json recorded; STATUSgenerated.
* Actualintegrationfoundwrongquick-open store: source432d0e clearsangle+32, notfade+20. Oldcontrolprobe/oracle sharedwrongmapping. Separatejudgecorrection retains48wordABI/allold2058rows, addsFade1.5samecohort+knownness; wrongstore/resetmutantsRED, fixed4116dev7716holdout strictPASS. Fivewhole640x480frames1248..1252matchoriginalexactlyafterobservedinputdeliveryalignment(native952/1052 vsreferencepress950/1050); productioninputs/oldjourneysunchanged. v3packet/privatefreshreviewfrozen. Globalmovie2presentoffsetstillseparate.
* Next: source-onlyMainclosurecompleted(build0/journey0/all10capturesexact/noOriginalExe), nowintegratereviewedfreshsaveCreation/Frame/Writer andfullMSGfont/raster/upload/frame. Rootprivatecomposition `/private/tmp/sadx-native-save-integration-stage` hasreviewednewmodules+arena/sprite/CaptionBitmap/signedFOVoverlays; runtimebridgesnotyetwritten. Preserveworkerpackets; noMainSavedFov/texture/Inputresetintegrationyet.
* SavedFovcorrection: BOTH nativeScreen.last_perspective andCameraAngle.last_angle actually3b2cbb4; signedSDKsharedSavedFovState reviewed. RemoveDisplay.last_perspective_whenbinding; current3aad0bc/copy3ab98ecdistinct. Packet `/private/tmp/sadx-saved-fov-stage/final-packet.json` surgicalpatches, unchangedoracles+freshreview; doNOTcopywholeoldreferenceheaders. Backend `/private/tmp/sadx-message-texture-backend-stage/frozen-message-texture-backend-packet.json` reviewed,actualMetal3readbacks; ownsrealpaletteonce/nosecondpool. InputReset40f350packet `/private/tmp/sadx-save-input-reset-stage/final-packet.json` underfreshreview; actualkeyboardrowsstart3b0e3e0, notlegacyshift3e2.
* Activeworkers: story_route(privateCharacterSelectpreview/resourcepack03),native_logo(privateactualUIScaleStack+frame-tailqualification404660),review_save_input_reset. NoMainworkerwrites/sharedbuilds. RootMainfullgatefinished; currentRootsource-onlyclosurebuildprivate. Referenceobserver68216/driver68215remainfrozen23255; neverkill. Useraudio localmix music.05/effects.22/voice2; nohardwareinteractionneeded. No pushes after1a8261f. Fullnativeacceptancegoal remainsactive.

### 2026-10-21 — Reference Emerald Coast completion and actual Mystic Ruins train arrival (reference worker)

* Existing observer68216/driver68215 continued from23255 using988 additional normal-input/observation commands; no guest writes, teleports, flags, save edits, restart or shared builds. EC goal first captured26644/action20, score4:30:50/40rings at26944, emblem award27184, actual Sonic/Tails Station Square return27544, free control27694 with visible Tails-unlocked message. One normal spike-gate hit25644; recovered rings/spindashed through, no deaths in this extension.
* Actual hotel pool→lobby→front street→station stairs→station interior28748→platform→open carriage door29868→closed doors29988→Mystic Ruins arrival30168. Frozen30238:mode5,stage33,act0,control1,idle Sonic(-9,213,1200),neutral keys/stick. Arrival screenshot inspected; read-only expectation passed. Preserve observer/driver and pinned history-recovery helper; no commands pending.
* Full replayable normal prefix2467commands: `reference/story-route-20261020/sonic-story-through-mystic-ruins-train-arrival.recorded.json`, SHA2566a88fd5d93d72580353be7a71b35d210cfc090729a687f3cfe15a7778be88071; paired `.recorded.evidence.json` has source/reference-only qualification, snapshots and state. EC-only2083-command prefix SHA256611060dcb38ae95b70c260db1eb16bcd4c361cc61bdd8d30c93139cd78ad6a96 also frozen. Durable `continuation-handoff.json` and livecheckpoint updated. Extension acquired live, not independently replayed; no native acceptance/Windows parity claim, no gate run or production code changed.
* Memory remains bounded at1.8GB physical footprint/229.7MB allocated heap after13842frames since recovery; read-only vmmap saved under durable-continuation/memory-at-mystic-ruins-arrival-30238.txt. Source SET/PE train assembly used only as navigation evidence. Next unattempted story route: descend Mystic Ruins station toward Eggman/Egg Hornet and Windy Valley.

### 2026-10-21 — Current CharacterSelect integration dependencies (Root, in flight)

Fresh-save native creation/restart and empty-profile01 are independently verified, implementation uncommitted pending its complete integration gate. HEAD e6917c8 contains separate judge preparation only. Existing reference observer/driver68216/68215 preserved at30238; EC/train extension awaits independent clean replay.

| Actual caller/callback | Canonical owner | Remaining binding/resource | Reviewed packet | Owner | Integration check |
|---|---|---|---|---|---|
| CharacterSelectMenu_Main5122d0 → Initialize5114e0 | existing task auxiliary CharacterSelectWork; bootstrap.character WORD16 distinct from menu selected byte | actual update/draw/input/dialog7–10/music3–4 | character-menu-stage/frozen-packet | Root | normal Adventure entry, cancel/reentry, real dialog/audio samples |
| Initialize5114e0 → CharSel_LoadA512bc0 | session preview task; existing texture lists/counters; shared SavedFov | real factory callbacks, actor action512910, one combined imported CharacterPack | character-select-stage/frozen-preview-packet-v2 | Root | reached lifecycle/all seven actors, no pose-only substitutes |
| CharSel_LoadA → palette412420(2), camera433410 | existing lighting tables/stage/time/queue palette; Display matrix/view::Camera | native device-light owner and actual camera task callback | selection-lighting-stage/frozen-packet; selection-camera-stage/frozen-camera-packet | Root | actual callback order, light draw snapshots, actor image |
| real Sonic49a9b0 → CCL_Init41caf0 | TaskWorkArena primary/collision; stable mutable model registry | clean PInitialize/animation table, actual actor common-tail/update/display; CCL packet finishing | sonic-selection-actor-stage/frozen-sonic-initialization-packet; collision worker private stage | story_route: CCL; Root: actor integration | real task cleanup/reentry/contact lifecycle under unchanged judges |
| all player factories and actual rendering callbacks | existing task/motion/player owners | remaining reached animation/model/draw helpers, authored resources | existing preview/Sonic packets; explicit uncovered branches | Root assigns next reached dependency | visible animated actors and source-native images, normal Sonic confirmation/story entry |

Policy correction: STYLE§8/ADR0007§5 permit typed imported physics parameters; the earlier compiled-only restriction was invented and is revoked. Guest adapters remain excluded from production. MainMenu visual and empty-profile regressions are being strengthened privately; native gate reporting now being corrected from actual machine-readable checkpoint summaries.

### 2026-10-21 — Native fresh-save persistence integrated, full gate0

* Actual native normal inputs create03 from populated snapshot and01 from an existing empty profile; restart, load/confirm, cancel and title return/reentry pass. Both files have identical1392bytes/checksum50276; imported/existing files remain unchanged. Real NowSaving950 image inspected/exactsource region, write951 thenMainMenu; final1300 MainMenu image inspected. Canonical save/input/FOV/caption/texture owners and real filesystem writer are connected, with actual nonzero music/voice/SFX buffers/error0.
* Fullgate `build/native-fresh-save-gate-final.log` actualexit0:247 nativeprograms,268 Pythontests(oneexistingfilesystemskip),4referencecheckpoints,requirednative FileSelect1850/MainMenu1850/FreshSave6050(includesempty2600). Record `native-fresh-save-integration-gate.json`; STATUS generated with actual native results and N3partial. Judge fixes committedseparately5511f66 after independentreview:98.4935percent stable sourceMainMenu pixels and black-raster regression, empty01create/restart, unique reference overlays, actual native result recording. Original timing/thresholds retained.
* R4failed earlier because shared defaultoverlay contained reference-created03; untouchedOct20binary gave identicalbadimage77.14. Freshisolatedoverlay usingcurrentbinary passesOLDgolden0.0; dirtyoverlay preserved. Other failedgate attempts/provenance/UIowner/stalemtimes are recorded; none countedgreen. One earlier AudioQueueStart -66681 remains unreproduced in100-generation unit experiment; later realapp/sourceonly/fullgate runs pass, no speculativefix.
*21current sourcejudges:16strictPASS/5FPpartial/0FAIL; partialsaving_message/message_frame/center_screen_sprite/late_sprite/queue_blank_frame staypartial. Tracked summaries still need separate judge commit. Source-only closure build+populated3450journey0 already verified without originalexecutables or gameobjects; newemptychecker was verified onMain andindependentreview, not claimedreruninthatexport. Evidence `native-fresh-save-connected.json` and `native-fresh-save-production-closure.json`.
* Next actual connectedcaller CharacterSelect5114e0: Root private runtime composition `/private/tmp/sadx-native-character-runtime-stage` binds reviewedUI/preview/palette/camera and actual scheduler; NOTyetcompiled/appverified. Correct packet API names reset_input503480→existingrelease_loading_font; update_input413920→calculate_ticks. SavedFrameIncrement3b11184 is a distinct newBSSowner, notlogic_increment3b11178. Existing bootstrap.characterWORD16/menu.player_characterBYTE remain distinct.
* ReviewedCCLpacket ready `/private/tmp/sadx-native-collision-initialization-stage/frozen-collision-component-packet/packet.json`; freshreview `/private/tmp/collision-component-independent-review.json`. Actualprimaryreference/status+sameTaskWorkArena; 120624valuesexact/26568FPpartials/14mutants. Native player_startup migration with canonical primary/motion binders finishing privately under unchangedjudge; Rootneedsactual earlySonic callback+animation table/common tail/draw. No fake actor/render success.
* New source-backed CharacterSelect music3/4 maps24charactr/103trial; private imports deliveractualsamples. DTO/onecombined3302pack+176voices packet `/private/tmp/sadx-character-selection-assets-stage/packet.json`; all162oldclips retained+14sourceclips. Source cue2047 is absent BOTHlanguages, explicitmissingasset, no substitute/suppression. Rootmustintegrate surgicalhooks/reader andpreserve onepack. Referenceclean2467command replay running detachedapp82604/driver82600; exact throughChaos6020 sofar, no newnativeclaim; liveobserver68216/driver68215 preserved30238MysticRuins. No pushes; complete native story goal remains active.

### 2026-10-21 — Native CharacterSelect caller, resource and first actor boundary (Root)

* Fresh-save creation/restart/empty01 is committed in f8c2875; required6050-frame native check passed in its recorded247-native/268-Python gate. New separate judge5311f40 registers CharacterSelect fidelity/resources. The actual Main native app now follows startup→fresh03→MainMenu→Adventure through CharacterSelect init/draw, palette2, seven real flags7 tasks and camera factory. Task/motion bindings share canonical owners and preserve Sonic aim16384. Real Question-first exec updates yaw16384→17112 and executes shared matrix/specular29/menu2 prefix; it then stops loudly at `native_basic_object_renderer`, frame1382. The first UI frame is source-transparent and still shows the outgoing logo: no full CharacterSelect/actors/image claim.
* One source-backed3302-record combined graph, label/completion metadata, dialog7–10,5music requests and176voice clips import through the real importer. All162 previous voice clips retained; missing source cue2047 remains an explicit request boundary. Actual composed CharacterSelect music delivery remains unverified while the frame stops; isolated24/103 sample-delivery units pass. Existing controller/backend and local audio gains(.05/.30/1.5) unchanged. No gameplay63FPS claim.
* Native source build/import0;8new registered units0. Main original-source judges have exact stored values: availability/preview/question/completion strictpass; menu733FP, camera25152FP, lighting11FP, labels2014FP, FileSelect340FP, PInitialize924FP remain partial. Camera canonical target exposed its new fingerprint-path portability defect after executing cases; the unchanged judge reran using a private copy of Mainprobe and identical Main source files. Separate judge correction pending. Fresh independent composition review caught/fixed Work.selected_character int32 vs globalbyte substitution using three original-ABI discriminator cases; complete source caller map retained. No thresholds, expected values or original verifiers changed in the port.
* First coherent Main fullgate actualexit2: legacy `player-auxiliary-effect-test` needs the now-reference-only Startup facade linkage. Python source-backed tests also expose private-only ROOT setup/Capstone interpreter prerequisites; fix separately, never skip. Evidence `reference/production-integration-20261021/native-character-select-caller-frontier.json`, raw logs `build/native-character-*`. Fullgate/STATUS refresh still pending these judge registrations. Root owns Main source/build; workers write private packets. No assets/binaries committed; native symbols contain no guest/Unicorn/legacy Startup facade dependency.

| Next actual caller | Canonical owner | Missing behavior/resource | Existing packet | Owner | Integration check |
|---|---|---|---|---|---|
| Question5125a0→dsDrawObject408530→DrawObject4034b0 | Display fog/queue/matrix/texture; one mutable object graph | actual object traversal/model draw77ef70 | Question approved; object_draw private strict2853 initialpass | Root integration/native_menu_judge recovery | real source prefix, shared graph identity, actual Metal model/image |
| Gamma483430 mode0/ID2, next scheduler actor | actual primary/motion; bootstrap clock/cutscene owners | PInitialize6, animation table, CCL/texture/event/weld/common-tail | PInitializev3/CCL/Sonic-entryv2 shared dependencies; Gamma recovering | sonic_entry_review worker; Root caller | normal reached initializer, mandatory common-tail, real callbacks |
| Sonic49a9b0 and remaining four actual actor callbacks | Task and one Registry/current state | complete constructors/update/display/animation | current-statev2 and Sonic-entry/catalogv2 independently approved; Sonic constructor tail/CCL approved | Root integration | no pose-only/seeded-tail substitute; input/cancel/reentry and natural Sonic story entry |

* Reference only: clean full2467-command EC/train replay completed77.45min,410/410capture state+images and finalsave byte-exact. `reference/story-route-20261020/clean-replay-20261021/final-verdict.json`. Original observer68216/driver68215 preserved; reference_ec_continuation owns new normal-input acquisition toward Egg Hornet. This does not satisfy native gameplay. Complete native Sonic story goal remains ACTIVE; continue after this integration/gate/commit.

### 2026-10-21 — User pause, process shutdown and requested push (Root)

* User explicitly paused the complete native-story goal, requested all running project processes stopped, and authorized pushing current work to main. All workers stopped. Gate/native test applications and original observer68216/driver68215 terminated; the earlier preserve-live instruction is superseded. No further implementation, recovery, builds or gameplay runs are authorized until resume. Logs, replay files and private recovery work remain on disk.
* Committed native frontier0600979: normal startup/fresh save/MainMenu→CharacterSelect preparation, real seven-task/camera creation and Question yaw/matrix/specular/texture prefix; explicit `native_basic_object_renderer` stop at1382. First UI frame remains transparent/outgoing logo. Full CharacterSelect and connected gameplay remain incomplete. Source build/import0;8new native units0;312Python tests0 with one pre-existing filesystem skip. FP partials remain partial.
* Separate judge corrections now qualify reference-only auxiliary-effect test linkage, source-root defaults, Python Capstone dependency via existing reference venv and canonical camera report fingerprints. Full camera26808cases still0value/25152FPpartial. The legacy menu-voice test retains all81requests/162requiredclips while14newCharacterSelect clips coexist; removing one old clip still aborts the exact162 assertion (mutant detected). New selection unit separately verifies176clips. Earlier fullgates failed2 at linkage then legacy clip-total fixture; both actual failures retained.
* Final `make -j10 gate` was STOPPED at user request: actual make exit−15/SIGTERM (`build/native-character-integration-gate-final-exit.json`). It reached native journeys after all native programs/Python discovery and4/4reference journeys; FileSelect1850 finished, MainMenu was interrupted. This is NOT a green full gate; do not regenerate STATUS as successful. Evidence `reference/production-integration-20261021/native-character-check-prerequisites-judge.json`.
* Reviewed private recovery remains LOCAL, not integrated/pushed: `/private/tmp/sadx-object-draw-stage/packet.json` (2918/5918strict,15mutants; fresh independent review approved); `/private/tmp/sadx-native-sonic-current-stage/frozen-current-state-packet-v2/packet.json`; `/private/tmp/sadx-native-sonic-entry-stage/frozen-sonic-entry-packet-v2/packet.json` (fresh stable-archive review approved); `/private/tmp/sadx-native-gamma-entry-stage/frozen-gamma-entry-packet/packet.json` (prefix only; independent review pending). Root shared mutable object owner/readiness bridge under `/private/tmp/sadx-native-character-runtime-stage` has independent approval and2918 unchanged object-source cases0.
* UNFROZEN private work preserved as-is: `/private/tmp/sadx-native-texture-selection-stage` (plain native selection/shared source algorithm; complete683legacy and3683/3683native strict,16mutants; no finalpacket); Gamma Stand extension in `/private/tmp/sadx-native-gamma-entry-stage` (true Stand3303, samegraph3324records, old3302prefix/22bindings exact; no finalresourcepacket). No game assets/binaries are committed.
* Resume at the actual missing caller: complete real403070 queued/current texture selection and cache binding before object drawing. Existing LogoRenderer only selects the current list; leaving queued-list NULL would falsely skip models via403250. Bind approved shared mutable graph/object traversal, then actual model77ef70; next scheduled actor is Gamma mode0/ID2. Retain all mandatory actor callbacks/common-tail/animation/collision/audio, normal Sonic story entry and the full acceptance route. Re-run the required full gate after resume; no completed-goal claim.

### 2026-10-26 — DiveMac orientation and controller dependency repair (track J, no green gate)

* Docs were already committed in da25501. Login Python is /opt/homebrew/bin/python3; REA Ghidra doctor and both app builds pass.
* All three native journeys pass: FileSelect 1850 frames, MainMenu 1850 frames, fresh-save 6050 frames. CharacterSelect still stops at native_basic_object_renderer.
* First full HEAD gate exits 2: windowed app-smoke crashes in libusb's unconditional call to the absent weak pipe2 import.
* The dependency builder now selects upstream pipe/fcntl for the macOS 14 deployment target. Identical SDL gamepad-init subprocess: copied library SIGSEGV, rebuilt library exit 0.
* The repaired windowed smoke reaches the AppKit run loop but receives no display frames; macOS screen capture also reports no display. That run was terminated, not counted as passing.
* Evidence: reference/production-integration-20261026/controller-pipe-portability.json. Physical controller delivery and the complete gate remain unverified.
* Next: run the full gate with a visible DiveMac GUI session, then land the prepared GOAL section 6 item 2 tooling packets.

### 2026-10-26 — Green gate on DiveMac at the CharacterSelect frontier (track J/V)

* Outcome: make -j10 gate exits 0 at 9e10e47 after the libusb deployment-target repair. The visible GUI session also passes the 120-frame windowed smoke check.
* Reference R1 through R4 pass. Required native FileSelect 1850, MainMenu 1850 and fresh-save 6050 frame journeys all pass.
* The existing independent startup comparison also passes all 16 exact state/image checkpoints. Python discovery passes 312 tests with one pre-existing filesystem skip.
* Gate evidence: reference/production-integration-20261026/divemac-head-gate.json. STATUS was regenerated from that real result.
* Native make play-native still reaches menus and creates/loads saves; CharacterSelect remains stopped at native_basic_object_renderer, frame 1382. No gameplay or 63 FPS claim.
* Next: integrate GOAL section 6 item 2 packets, acquire the two missing reference return-transition captures, then recover the next reached CharacterSelect dependency. No push.

### 2026-10-26 — N3b dependency map before packet recovery (track J/S, tooling gate pending)

The native frontier remains Question drawing at frame 1382. Integrate in reached-call order; each packet must pass its unchanged judge before use.

| Actual caller/callback | Canonical owner | Missing behavior or resource | Packet | Owner | Integration check |
|---|---|---|---|---|---|
| Question selects menu textures; njSetTexture 403070 | Display current and queued lists, texture pool/cache and palette state | Queued/current selection and real surface cache binding | packet/native-texture-selection, to recover from rollout | Root | Queued list is live before 403250; unchanged selection oracle and cancel/reentry |
| dsDrawObject 408530 to DrawObject 4034b0 | Session single CharacterPack; shared mutable object view still to bind | Guarded traversal preserving object identity | packet/object-draw, to recover | Root | Real Question traversal reaches model draw; unchanged oracle and graph alias checks |
| Model draw 77ef70 | Display matrix, shared graphics Draw and Frame | Original basic-model conversion and actual Metal submission | Next reached renderer packet | Root | Source-backed Question pixels and draw-suppression mutant |
| Gamma mode 0 / ID 2, Sonic 49a9b0 and other preview callbacks | Actual Task primary/motion, player registry and imported actor tables | Full initialization, CCL, animation, common tail, update and display | Durable actor packets after their dependencies | Root | All real actors draw and survive cursor/cancel/reentry; no static substitutes |
| Character menu confirmation to Sonic story | Bootstrap/menu/save owners and actual sound resources | Normal confirmation and first story callee; cue 2047 stays explicit missing asset | Reached story packet | Root | Natural Sonic entry, source images and delivered music/voice |

### 2026-10-26 — GOAL section 6 item 2 tooling integrated (track V, gate rc 0)

* Outcome: the full strengthened gate passes at b833ed4. Native menus/save paths remain visible with make play-native; CharacterSelect still stops at native_basic_object_renderer, frame 1382.
* Native closure force-loads every archive member, checks nm symbols and keeps the unchanged 125-source product set in native-sources.txt. The hidden ground-acceleration guest-link mutant fails both checks.
* Readability now ratchets large decimals, emulator arithmetic and address comments: baseline totals 233, 3322 and 1059. Naming constexpr literals changes the metric, not the game source.
* All 50 native captures and reference R2/R3 require qualified content; genuine clear/rich-raster mutants fail. Both return transitions retain source frame 1450 and the unchanged ceiling; exact pixels occur one source frame later.
* Startup parity is required in the gate. A strict 520-frame normal-input trace stays failing on unrecovered native player/camera owners and the movie-skip mode difference, native 452 versus reference 453. No mismatch is aligned away.
* Gate rc 0: 255 native programs, 364 Python tests with one existing filesystem skip, R1 through R4, three native journeys and 16 exact startup comparisons. Evidence: reference/production-integration-20261026/tooling-integration-gate.json; STATUS generated.
* Stale census guidance and generated status were corrected; pre-October 19 journal text is preserved verbatim in docs/history. No game oracles were changed or rerun for this tooling step; existing partials/failures remain.
* Next: one bounded extraction attempt for texture selection, then fresh recovery if incomplete, under unchanged oracle/mutants/holdout. Packet branches/worktrees are durable; no push.

### 2026-10-26 — Bounded packet salvage and fresh recovery started (track S, no new gate)

* The reusable static extractor is committed in ca14482; 18 focused tests pass and are registered in Python gate discovery. Transcript commands are never executed.
* One texture-selection attempt recovers nine authored files but reports 196 unsupported operations; one object-draw attempt recovers zero files and reports 280 unsupported operations. Both are incomplete and untrusted.
* Raw manifests/snippets stay in build/salvage. Small evidence and delegated task identities are in reference/production-integration-20261026/packet-recovery-started.json.
* Fresh texture recovery runs on packet/texture-selection-core; fresh object wrapper/traversal recovery runs on packet/object-traversal-core. Both own private worktrees and builds; Root owns composition and the next full gate.
* Object source dossiers survive under reference/inventory-raw/native-object-render-recovery-20261021. Basic-model dossiers also survive under native-basic-model-render-recovery-20261021; context_bundle needs an explicit nested cache directory to find those.
* Root has not trusted or integrated recovered behavior. Require exact source/oracle evidence, mutants, holdout and fresh STYLE review before each packet is consumed. No Ghidra during a gate.
* Native make play-native still reaches menus/save paths and stops at native_basic_object_renderer, frame 1382. Next dependency is real queued/current texture selection and cache binding, then shared graph traversal and model drawing.
* Last full gate remains tooling-integration at b833ed4, rc 0; no gameplay, CharacterSelect completion or 63 FPS claim. Continue automatically when the active recovery tasks return; no push.

### 2026-10-26 — Native shared object/texture composition at the real model boundary (track J/S, gate rc 0)

* Approved texture core 3878f33, typed gate and object traversal now share Display's actual owners and Session's one mutable ObjectState. Root code is frozen in 940dca3; the normal native route reaches native_basic_model_renderer at frame 1382.
* Source-only archive builds without original EXE/DLLs or prebuilt game objects and reaches the same model boundary; its image is byte-exact to Main. Both still show the outgoing title fade, not CharacterSelect actors.
* Root preserves strict 683 legacy, 3669 development/holdout texture cases, 4256/4096 gate cases and 2918/5918 object cases. Four binding mutants fail assertions; object mutants remain 18 oracle plus one alias-unit detection. Downstream sprite/queue/color/FOV partials remain partial.
* A context review found the SpriteImmediate caller is 78d140, not 77f440. The first combined gate was stopped with actual rc 2 before recording green. Correction cb86c98 preserves requested memory and returns cache format; 3408 development and 5408 holdout cases match, and five mutants fail.
* Fresh correction review ced9052 approved; corrected source-only archive also builds and reaches the identical frame/image. Current source/report commit is 1f13f69. No old oracle, expected input or tolerance changed.
* Combined gate at 1f13f69 exited 2: two archival replay checks used mutable build paths. The no-display windowed smoke also waited and was terminated; no green gate was recorded. The separate corpus judge correction preserves all expected hashes.
* Combined gate at 04c40ae now exits 0: 262 native programs, 386 Python tests with one existing filesystem skip, R1 through R4, three native journeys and 16 startup comparisons. Record: reference/production-integration-20261026/object-texture-integration-gate.json; STATUS generated.
* Ten fresh strip, buffer and CorrectMaterial dossiers are retained on packet/normal-uv-strip at 5eb554c; Ghidra closed before the gate. The next reached call is still njDrawModel 77ef70. Independent strip and model packets plus Root material correction are under verification, not runtime claims.
* Default/alternate object rotation, late queue and real model rendering remain named loud seams. Native gameplay, full N3b, controller requalification and 63 FPS remain unverified. No push.

### 2026-10-26 — Reached model closure recovered; native binding in progress (track J/S)

* Main retains the recorded gate rc 0 at 04c40ae: 262 native programs, 386 Python tests, R1 through R4, three native menu/save journeys and 16 startup comparisons. The native app still stops at native_basic_model_renderer, frame 1382.
* Original strip and PolyBuff helpers are frozen at 1960fed; CorrectMaterial at 1a5a0f3. Fresh review 95913d8 approves both bounded components. Their FP partials remain partial; no GPU or N3b approval.
* Material correction has 4227 development and 6227 holdout cases with zero value mismatches, 3231 and 4567 flag differences, one ordering unit and five caught value mutants. Strip has 1014 and 2662 cases, 154 and 198 flag differences, 12 checks and seven caught mutants.
* Model wrapper/material/environment recovery is frozen at 9220d1b. It preserves 2427 and 3427 cases with zero value/order mismatches and 172 and 274 FP partials; seven mutants are caught. Its original oracle, inputs and API/state receipts stay unchanged after fixing the live float-matrix borrowing interface. Fresh review is active.
* CorrectMaterial Power belongs to the existing active lighting palette: LSPalette plus SP_pow offset 48. The reached Question material requires environment mapping. The source evidence and canonical mapping are in basic-model-material-ownership.json.
* Root integration lives on packet/basic-model-binding in /Users/burbujamc/Developer/sadx-wt-basic-model-binding, at 5ccc04f. Reviewed strip/material sources are byte-identical; 878 judge inputs have zero drift. Native runtime attachment and product source registration remain pending.
* Full InitPolyBuffers and its shared legacy owners are being migrated on packet/polybuff-initialization under unchanged legacy judges. Do not duplicate the nine buffer heads, scratch allocation or clear block, hardcode a capacity, or fake initialization of only the reached buffer.
* Next: close model review and initialization ownership, bind the real shared device and generated texture coordinates, run normal-input Question output, then continue the actual actor controllers. All Ghidra providers are closed. No push.

### 2026-10-26 — Native model pipeline reaches Gamma (track J/S, combined gate pending)

* packet/basic-model-binding now reaches native_gamma_player_controller at frame 1382 under the same normal fresh-save input. Native app build and forced closure exit 0; diagnostic journey exits 1. Main's last recorded full gate remains 04c40ae, rc 0.
* Source buffers, shared geometry, material correction, environment coordinates, transforms, strip conversion and native frame submission are bound. Runtime stage faf1d87 received bounded review 635df95; no actor pixels or N3b approval.
* Root found and corrected an untextured-material adapter mistake in 004d03f: 78bba0 must unbind the cache, not call 77fc50 texture cleanup. Regression checks preserve loaded references/surfaces and the cache minus-one guard.
* Five native binding mutants compile and fail assertions: suppressed draw, missing stream retain, wrong Power, swapped vectors and swapped view/reset owners. Earlier component FP partials remain partial.
* Full canonical initializer bdf110a received fresh review afc50a7 and is integrated at 7bacea7. Actual Display startup a316c9a initializes all nine buffers from the live library count state, allocates scratch, retains only workspace identity and discards buffers at frame begin.
* Rendering composition now uses actual startup, with the test-only buffer owner removed. Device, geometry and composed model units pass. Native/reference coexistence runs actual native constructor and nine reference calls in one process, exit 0. No direct-workspace byte consumer is recovered.
* Latest binding branch commit is 46f561f in /Users/burbujamc/Developer/sadx-wt-basic-model-binding. Fresh startup-binding review, explicit fixture-only build rules, judge registration, source-only product repeat and combined gate remain pending.
* Gamma recovery runs on packet/gamma-selection-core; shared current-owner migration runs on packet/player-current-owners under unchanged Sonic judges. Gamma borrows the shared slots and never adds shadows or super-byte writes.
* Fresh full E102 483430, InitGammaAnimData 7ca300 and InitGammaWeldInfo 7cb560 dossiers are retained at packet/normal-uv-strip commit 0eed0d8. Ghidra exited 0 and closed before gate preparation; no 7cdd60 guess was queried.
* Continue through actual actor callbacks; all-preview initialization/update/drawing, cancel/reentry, story entry, gameplay and 63 FPS remain unverified. No push.

### 2026-10-26 — Model source-only repeat and gate preparation (track J/V)

* Binding branch packet/basic-model-binding is clean at 1b7b94d. Its maintained-source export 88eb56e builds without game EXE/DLLs or prebuilt game objects, reusing only pinned source-built SDL/libusb.
* The exported native app follows the same normal fresh-save input to native_gamma_player_controller at frame 1382, actual exit 1. Capture 1382 is byte-identical to the binding frontier. No all-actor pixels or N3b claim.
* Explicit compatibility recipes apply guest/polybuff_owners.hpp only to frozen fixture TUs; no global or inherited CXXFLAGS changed. Seven legacy/new units pass with original manifest arguments. An initial ninja-view invocation omitted its required trig argument and failed usage; corrected invocation passes.
* Root reran unchanged system init 600, device setup 2000 and frame calls 3969 cases with zero mismatches; the default initializer target passes 152 cases. Producer dev/holdout and inherited FP partial limits remain separate.
* Symbol generation now uses pinned source headers/labels with read-only local Git metadata. Provenance, readability, layers and owner checks pass; the updated judge manifest protects 893 inputs with zero drift. No original expectation or tolerance changed.
* Source-only and setup receipts are committed under reference/production-integration-20261026 in the binding branch. Final startup and shared-current review is active; it must finish before the combined full gate and Main code integration.
* Shared current-owner migration 28b3974 on packet/player-current-owners preserves Player 28800/2840 FP partial and Actions 30192/2172 FP partial, three old units, 257 worlds and seven mutants. Root review/native consumption remain pending.
* Gamma core recovery uses actual 483430 source. Its body has no direct event 580 call; 49fb10 and 4c5420 remain neutral setup seams. Full source corrected earlier guesses; no guessed event or TimeZero implementation is accepted.
* Main's last recorded full gate remains 04c40ae, rc 0. Continue final review/gate, then the actual Gamma callback and its reached dependencies; the complete Sonic story route remains active. No push.

### 2026-10-26 — Model landed; windowed gate stopped without display frames (track J/V)

* Main 6b617c8 contains the reviewed model/material/geometry/device and canonical nine-buffer startup closure. Normal input and the source-only export both reach native_gamma_player_controller at frame 1382, actual diagnostic exit 1. N3b remains open.
* Full make -j10 gate exited 2. Compilation, unit and Python sections completed, but required windowed smoke PID 41327 emitted zero frames while macOS reported Display Asleep: Yes. The process sample showed the AppKit event loop idle.
* A bounded caffeinate assertion woke the display; normal NSRunningApplication activation returned false and the smoke stayed idle. Root killed only that exact stalled smoke, then observed make return 2. No green gate was recorded. Evidence: model-startup-integration-gate-failed-display.json.
* User GUI readiness is pending. Require a fresh real windowed smoke before rerunning the full gate; do not infer readiness from screencapture alone or alter gate expectations. Last recorded successful full gate remains 04c40ae, rc 0.
* Gamma's build pause is revoked after the actual gate terminal. Its final source/oracle/unit/mutant/holdout work may resume privately; no Ghidra or app launch without Root coordination.
* Root prepared the approved shared current owners in packet/gamma-runtime-binding, /Users/burbujamc/Developer/sadx-wt-gamma-runtime-binding: db0edf6, b00f413, 281b6de. Core-only actor-current unit exits 0. No Main code or gate source was changed during the run.
* Continue GUI smoke/full gate and the reached Gamma callback. All actor drawing, cancellation/reentry, Sonic confirmation, gameplay and 63 FPS remain unverified. No push.

### 2026-10-26 — Native model/startup full gate green (track J/V)

* Full make -j10 gate retry exits 0: 270 native programs, 386 Python tests with one existing filesystem skip, R1 through R4, three native menu/save journeys and 16 startup comparisons. Record: reference/production-integration-20261026/native-model-startup-gate.json; STATUS generated.
* Fresh windowed smoke drew 120 frames after the user restored the visible GUI. Prior display-stalled attempt remains recorded as rc 2; no checker or expectation was changed. All providers were closed during both gates.
* Native source-only export and normal fresh-save input reach native_gamma_player_controller at frame 1382, diagnostic exit 1. The inspected capture is still outgoing title fade; no all-actor or N3b qualification. Earlier FP partials remain partial.
* Gamma mode 0/common-tail core 3477fda received fresh bounded review 0acbb8f. Root imported it only into packet/gamma-runtime-binding at 9f5877a; actual lower calls and product binding remain pending. Shared current owners 28b3974 are in that same worktree.
* Gamma asset worker resumed after the actual terminal. Strict import produces 3328 records, preserving 3302 existing encoded records and 22 bindings. Original recipes/weld and inverse checks pass; final review and product consumption remain pending.
* Matrix numbers 54, 30, 39, 2 and 37 are animated Ninja preorder cache indices for GetMMMatrix, not E102_OBJECTS export rows. Root independently confirmed the 77-node child/sibling traversal and exact pointer identities. Matrix contents require the actual animation cache; no static-pose fallback is accepted.
* Next: finish Gamma assets/review and current-owner fixture validation, bind the actual controller with existing native PInitialize, then recover its first real missing lower call. Continue all preview actors, cancel/reentry, audio, Sonic story and the full route. No push.

### 2026-10-26 — Native Gamma initialization reaches actual CCL boundary (track J)

* Private packet/gamma-native-binding connects the actual TitleScene callback, shared current State and eight-slot Registry to real PInitialize, imported parameters and all 91 animation recipes with real Stand 0. Source algorithms and frozen judges stay unchanged.
* Normal fresh-save input exits 1 at frame 1382 at native_gamma_CCL_Init. Inspected screenshot remains the outgoing title screen. No actor-pixel, N3b, GPU or story claim.
* Actual binding unit, frozen Gamma core unit and frozen startup unit exit 0. Consumer checks distinguish actual bootstrap timer bytes and cutscene task nullness from unrelated state. Force-load native closure exits 0 without guest or PE dependencies.
* Unchanged startup oracle rerun has 2,004 cases, zero value/boundary/resource/control mismatches and 924 FP flag partials; existing script exits 0, verdict remains partial. Inherited Gamma 1,422/1,080 cases remain partial with 498/690 FP differences and rc 2.
* Proof, source hashes, exact app command and limits are in reference/production-integration-20261026/gamma-native-binding. Compiler/test registration and receipt refresh are separate from implementation. Root owns fresh review and full gate; no provider, full gate or push run here.

### 2026-10-26 — Reviewed native Gamma composition reaches collision (track J/S)

* Native TitleScene now runs the approved Gamma core through real PInitialize, imported 91-entry animation table and request 0. Normal input stops at native_gamma_CCL_Init, frame 1382, actual diagnostic exit 1. The inspected image remains outgoing title; no actor or N3b claim.
* One PlayerSystem owns shared current slots, eight-slot Registry and Gamma state. Arena references determine player allocation identity; captured old/null current-player publication is preserved. NativeAccess exposes initialized fields without additional runtime legacy debt.
* Original predicate leaves pass 4867 development and 1795 holdout cases, all timer byte combinations and five mutants. Binding, frozen Gamma/startup units and force-load native closure pass. Unchanged startup oracle has 2004 cases, zero value/boundary mismatches and 924 FP partials; partial is not pass.
* Fresh review 8394d3c approves bounded composition and predicate leaves with 67 matching identities and no blockers. Tests were not rerun by the reviewer. Root integration registers 902 protected inputs with zero drift and no old expectation changes.
* Source-only candidate build and combined gate remain pending. Collision recovery is isolated in its own packet; later textures, welds, effects, animation cache and drawing remain explicit seams. Last Main full gate remains rc 0 from the model/startup slice. No push.

### 2026-10-26 — Native Gamma integration full gate green (track J/V)

* Full make -j10 gate at 9fa9966 exits 0: 274 native programs, 400 Python tests with one existing filesystem skip, windowed smoke 120 frames, R1 through R4, three native menu/save journeys and 16 exact startup comparisons. Record: native-gamma-integration-gate.json; STATUS regenerated.
* Reviewed Gamma initialization now runs through real native PInitialize and the imported 91-entry animation table/request 0. Normal-input source-only archive builds 0 and stops at native_gamma_CCL_Init, frame 1382, diagnostic exit 1. The inspected image is still outgoing title; N3b and actor/GPU qualification remain open.
* Original predicates, current owners, Gamma core and composed native tests run in the gate. Startup remains 2004 cases with zero values/boundaries and 924 FP partials; inherited Gamma partials remain partial. No gameplay or new physical-controller qualification.
* The interrupted registration attempt remains actual rc 143. The next attempt exited 2 at a stale 3302-record consumer assertion. Separate judge commits add the missing core unit row and exact 3328-record/766112-byte expectations, preserving original prefix/bindings and malformed checks. Fresh review 99f6e0b approves that bounded correction.
* Collision component 78c2c59 has fresh bounded review 70965e5. Private Gamma collision draft 6596719 is released for focused qualification after the actual gate terminal; it must report its next real stop before integration.
* Ordinary LoadCharTextures 421280 is distinct from selection wrapper 512550. Existing lower texture primitives may be reused only after complete original-wrapper proof; no guessed delegation or count mutation is accepted. Root starts owned source analysis now that the gate is terminal.
* Continue actual collision/texture/weld/effects/animated-cache calls, all preview actors, cancel/reentry, audio and Sonic confirmation, then the full native story route. No push.

### 2026-10-26 — Reviewed canonical Gamma collision reaches ordinary texture load (track J/S)

* Canonical collision component 78c2c59 and native binding 6e9a1ec have fresh bounded reviews 70965e5 and d28e14f, with no fidelity blockers. Two comment-only review corrections clarify the helper and still-unbound common-tail range seam.
* Private normal-input app stops at native_gamma_load_character_textures, frame 1382, diagnostic exit 1; image remains outgoing title. Real CCL_Init, live status/info aliases, full 48-byte imports and the first extent store now run. No range recalculation is invented after the height overwrite.
* Native binding/core/startup/component units and force-load closure pass; seven component and five composition mutants are caught. Gamma 1422/1080 cases retain 498/690 FP partials; startup 2004 retains 924; component 7964/8864 retains 6462/6834. Values match; partials remain partial.
* Root registers the component unit and unchanged original judge paths in a separate setup commit, extending the composed consumer to its next source boundary. Judge has 905 protected inputs and zero drift; no old original oracle, probe, mutant, tolerance or expectation changed.
* Last recorded Main full gate remains native-gamma-integration-gate.json, rc 0, at the prior CCL stop. This collision integration still needs the combined consumer rebuild, source-only export and full gate; no actor/GPU/N3b claim.
* Ordinary 421280 source is now complete and its owned provider closed. Its recovery proceeds separately using existing texture owners and lower primitives, with no substitution of selection wrapper 512550. Continue the actual source path, then all preview actors and Sonic story. No push.

### 2026-10-26 — Reviewed ordinary texture path reaches Gamma weld store (track J/S)

* Ordinary LoadCharTextures 421280 and its runtime composition have fresh bounded reviews 7ad2c4b and f83e6a9, with no blockers. It uses the existing regular-loader state/services and invocation-local borrowed descriptors, canonical lists and loaded bytes; selection wrapper 512550 is not substituted.
* Private normal input stops at native_gamma_weld_binding, frame 1382, diagnostic exit 1. Read-only snapshots show Gamma's actual loaded count 1 before its callback and 2 afterward, with 762 texture slots unchanged. The image remains outgoing title; no actor or N3b claim.
* Real cold/warm archive/manager unit and force-load closure pass. Wrapper has 5297 development and 4096 holdout cases strictly equal, ten mutants caught; downstream regular textures has 609 strictly equal cases. Six runtime composition mutants are caught. Existing Gamma/startup results remain FP partials.
* Root's maintained compiler recipes and native lower-loader unit pass; fresh development comparison passes 5297 cases. The original holdout is retained unchanged. Isolated probe/unit recipes and report tracking are separate judge commits; 909 protected inputs verify with no old original judge changes.
* The combined source preserves both earlier collision comment corrections; reversing only those comments yields the reviewed texture candidate exactly. New runtime binding resolves the duplicate ordinary-loader annotation; source/provenance/readability checks pass. Amy's unrecovered extra loader fails loudly.
* Last full Main gate remains native-gamma-integration-gate.json, rc 0, covering the preceding CCL stop. This combined collision/ordinary-texture slice still needs the maintained executable rebuild, source-only export and full gate.
* Actual next dependency is the imported Gamma weld-table assignment. Root obtained complete PJoinVertexes and cursor initializer/expander source context after the gate; provider is closed. Continue the exact call chain and then all actors, cancel/reentry, audio, Sonic confirmation and story. No push.

### 2026-10-26 — Collision/texture source-only and headless checks; display gate failed (track J/V)

* Source-only export of bfceb0a builds 0 without EXE, DLL or prebuilt game objects. Normal input reaches native_gamma_weld_binding at frame 1382, diagnostic exit 1; the inspected image hash is unchanged outgoing title. Receipt: native-collision-texture-source-only.json.
* Combined make -j10 gate exits 2. All 275 native unit invocations, 400 Python tests with one existing filesystem skip, native closure and source checks passed; required windowed smoke emitted no log and stayed idle while macOS reported display asleep.
* A bounded wake and successful application activation did not resume the smoke. Root terminated only stalled child 49563 with SIGKILL after SIGTERM did not exit; smoke status 137, make status 2. No green gate was recorded, no expectations changed. Evidence: collision-texture-gate-display-failed.json.
* Separate make -j2 journeys native-journeys native-startup-diff exits 0: R1 through R4, all three native menu/save journeys and all 16 startup comparisons pass. These headless results do not replace the failed windowed gate. Evidence: collision-texture-headless-verification.json.
* Visible GUI restoration is pending before a fresh required smoke/gate. Last successful full gate remains native-gamma-integration-gate.json, rc 0, at the previous CCL stop.
* Gamma weld/cursor worker is released for private qualification after the actual terminal. Source-backed draft uses one mutable weld table, per-player reference and the real cursor buffers; focused tests reach native_gamma_load_setup_resource. Final holdout/receipts and fresh review remain pending.
* Keep the full N3b and native Sonic story route active. No actor/GPU completion or gameplay 63 FPS claim; no further push since the user-requested bfceb0a push.

### 2026-10-26 — User stopped resources and requested publication

* User explicitly requested stopping all resources and pushing current progress to Main. Task-owned processes and child agents are stopped; do not resume builds, providers, recovery or automatic goal work without a new user instruction.
* Main includes the independently reviewed Gamma weld/cursor integration. Maintained portable cursor unit, 768-case original development comparison and both native consumer units pass. Frozen original holdout has 768 exact cases; eight mutants are caught. Next observed private app stop is native_gamma_load_setup_resource, frame 1382, exit 1; image remains outgoing title.
* Required visible smoke passed 120 frames after GUI restoration. The subsequent combined gate retry was interrupted before a terminal result; do not report its stale earlier exit file as a new result. Earlier display-failed gate remains rc 2; last complete green gate remains the prior Gamma integration, rc 0.
* Weld/cursor source-only export and full integration gate remain pending. No actor/GPU/N3b/story completion claim. Portable sprite registration constructor and its review remain on packet/gamma-setup-sprite and packet/review-gamma-setup-sprite; definition/import and actual Gamma binding remain unproved.
* All packet branches/worktrees and evidence are preserved. Publication follows this entry; no new recovery or tests were started for shutdown.

### 2026-10-31 — Complete refactor goal researched; implementation remains stopped

* User requested a complete readability and modularity refactor before further game development, and asked for the researched starting prompt only.
* Source audit at 93fa912 and the reusable implementation brief are in RESEARCH-complete-refactor-2026-10-31.md and PROMPT-complete-refactor.md. Invoking the brief records the scheduling change while retaining fidelity and product milestones.
* Live lexical scope contains 495 files, 1,454 address identifier occurrences and 61 recognized address calls. Sonic dispatch and constexpr instruction tables expose additional checker blind spots; these are indicators, not unique function counts.
* Scope includes existing recovered behavior outside the native build and inside legacy reference composition. Genuine adapters, provenance and justified numerical helpers remain; unrecovered gameplay is a separate inventory.
* User also requested an advice/review contact path. The brief identifies this research thread and verified T3 read/send tools; fresh independent reviews retain the delegate-task workflow.
* No source implementation, build, game run, oracle, gate or decompiler provider was started. The last complete green gate and the pending weld/cursor verification limits above remain unchanged. No push.

### 2026-11-01 — Complete refactor campaign activated; baseline in progress

* User invoked PROMPT-complete-refactor.md. ADR-0009 and GOAL now prioritize the complete maintained-code refactor before further game development; milestones and fidelity remain unchanged.
* Initial versioned inventory accounts for 3,648 tracked paths, including 1,615 maintained/script entries and 83 explicit STUB annotations. There are 1,601 open semantic reviews; this is source accounting, not campaign completion.
* Fresh unchanged render oracle has 8,209 cases and zero mismatches. Both queue lifecycle paths have 600 cases, zero value mismatches and 402 FP partials. Complete per-case outputs and mismatch identities are frozen in production-integration-20261101.
* The full make -j10 gate is running in build/refactor-baseline-20261101. Windowed smoke and force-load native closure pass; no fresh green gate is recorded yet. Clean source export is prepared; native frontier/source build and remaining journey checks are pending.
* Read-only advice selects the shared render-state, packed-blend and device-write boundary as the first proposed system. Signature-aware dispatch checks and reviewed instruction-table classifications precede behavior edits. No source behavior or inherited judge changed; no push.

### 2026-11-01 — Fresh refactor baseline gate and native source export verified

* Full make -j10 gate exits 0: 278 native programs, 400 Python tests, windowed smoke120, native force-load closure, R1–R4, all three native menu/save journeys and sixteen startup comparisons. Receipt: refactor-baseline-gate.json; STATUS regenerated.
* Gate retains seven skips: six optional qualified-corpus tests and the existing filesystem case-alias skip. Separate unchanged corpus replay passes all six tests, including original rasters and suppression mutants; receipt: content-offline-receipt.json.
* Clean source archive builds native app and force-load closure with exit 0, no EXE/DLL or prebuilt game objects. Only pinned SDL/libusb dependency installation reused; maintained code and numerical libraries rebuilt.
* Main and exported app reach native_gamma_load_setup_resource at frame 1382, diagnostic exit 1. Selected state fields and screenshot hash match; inspected image is outgoing title. No actor/GPU/N3b/story/gameplay63FPS claim.
* Dispatch-signature and constexpr-table judge candidates are committed in packet/constexpr-table-review and under fresh independent review; not integrated. Main behavior and inherited judges remain unchanged. Render consumer baseline oracles continue in the dedicated build directory.
* Storage coordination received a read-only inventory of 1.47 GiB of historical generated candidates. No moves, service changes or writer interruptions; await the shared archive tool contract. No push.

### 2026-11-01 — Enforcement checkpoint gate green; shared render work continues

* Full SADX_CONTENT_CORPUS enabled make -j10 gate exits 0: 278 native programs, 429 Python tests with the existing filesystem skip, smoke 120, R1–R4, all three native menu/save journeys and sixteen startup comparisons. Receipt: refactor-enforcement-gate.json; STATUS regenerated.
* Signature-based dispatch and fingerprinted constexpr review now run in the gate. 113 proved sites and 49 table declarations are measured; 14 table migrations and 1 table review remain open. Unresolved callable tokens are report-only, not alleged dispatch.
* All 914 inherited protected inputs are preserved; 921 paths verify. The isolated refresh initially omitted 53 local-only frozen corpora, caught before Main integration, then restored byte-identically. Review findings and Root's tested final qualifier correction are retained.
* Shared blend cluster 7fe9f36 has fresh bounded STYLE review 942ae30, exact two blend judges with 8,209 cases each and five valid mutants caught. Nine consumer scripts retain five FP partials; lifecycle 600-case full-word/flag identities match baseline. Clean updated source build is running privately; no whole render-system completion claim.
* New depth sub-judge baseline with 1,998 cases is exact. Review 3cbf412 found missing callback/pending observations; separate correction b40093c observes both and catches six valid faults. Final holdout remains reserved; target/manifest integration and fresh qualification remain open.
* Storage ancillary duties completed privately: real canary/original-path restoration passed, four historical dirs offloaded, manual queue enabled/empty, qualified pin 29e0e801 updated without new transport. Original complete-refactor goal continues automatically; no push.

### 2026-11-01 — Shared render blend/depth core integration qualified

* Full qualified-corpus make -j10 gate exits 0: 279 native programs, 429 Python tests, one inherited filesystem skip, smoke 120, R1–R4, three native menu/save journeys and sixteen startup comparisons. Receipt: shared-render-core-gate.json; STATUS regenerated.
* Native and legacy consumers share packed-blend and ordered blend/depth decisions. Canonical packed owners remain borrowed within each runtime world; callback device reacquisition, partial stores and full-width depth-write values are preserved. Legacy fixture/PC compatibility interfaces remain open migration debt.
* Both unchanged blend judges have 8,209 exact cases; corrected depth observer has 1,998 exact cases and post-review 1,024-case holdout. Five valid blend mutants and six valid depth mutants caught; fresh bounded STYLE reviews approve. No whole renderer/module completion claim.
* Nine affected consumer scripts retain five FP partials. Full lifecycle outputs match all 600 frozen cases and all 402 FP partial identities per backend. Clean source app and native force-load closure build successfully; same frame 1382 explicit resource stop and outgoing-title hash.
* Menu/save semantic review and reset ownership context are prepared separately. No actor/GPU/N3b/story/gameplay 63 FPS or new controller qualification; complete maintained-code refactor remains active. No push.

### 2026-11-01 — Shared menu progress naming and exact stage shape qualified

* Full qualified-corpus make -j10 gate exits 0: 279 native programs, 431 Python tests, one inherited filesystem skip, smoke 120, R1–R4, three native menu/save journeys and sixteen startup comparisons. Receipt: menu-progress-gate.json; STATUS regenerated.
* Shared SDK story flags, selection roles and exact save-stage dimensions replace numeric policy in the reviewed predicate files and their actual consumers. Existing algorithms, current-character final-stage quirk, byte wrapping and live Metal flag writes are preserved. No owner or lifetime moved.
* Fresh source review ae1c097 approves four named predicate files. Eight unchanged judges and six units qualify the packet; all 733 Character Select and 270 title FP partial identities and full replay outputs remain exact. Six valid mutants caught; post-review fresh-seed runs have 4,436 and 8,536 exact cases.
* Canonical render comparisons are tracked separately: six pass, five inherited FP partials. The proved lower render readability allowances are tightened; all 928 protected inputs verify. Semantic inventory records seven conforming files, twelve migration findings and 1,605 open reviews; complete module/campaign ownership remains open.
* Save-completion packet ed643ae with callback tests is private, awaiting fresh review and final qualification. Session save-owner context identifies seven legacy option/life bytes that must move with a complete record owner; no shallow replacement container added. No push or new gameplay claim.

### 2026-11-01 — Complete current and backup save record owner qualified

* Full qualified-corpus make -j10 gate exits 0: 280 native programs, 431 Python tests, one inherited filesystem skip, smoke 120, R1–R4, all three native menu/save journeys and sixteen startup comparisons. Receipt: canonical-save-owner-gate.json; STATUS regenerated.
* One typed save::Profiles owner carries current and menu-backup records across native/reference worlds. All native consumers and seven former reference option/life bytes move together; availability remains reference-only, with exact lazy failures and callback visibility. Both complete 1,392-byte source extents retain loss/overlap checks.
* Main replay preserves all 2,600 native outputs, 2,526 original comparisons and 74 exact default native-boundary identities. Post-review cohort has 2,519 exact comparisons and 81 explicit boundaries; different inputs, not a source regression. Original FP flags remain unobserved by this leaf judge; native FP words stay exact. Five valid mutants caught; bounded review d784be8 approves.
* Reviewed save-completion source and registered callback test are included. Default 1,000 and fresh 4,096 cases are exact; control replay retains all 938 FP partial identities. Character-completion header preprocessing is identical after moving three instruction comments to evidence; 2,399 original cases exact.
* All 934 protected inputs verify after explicit parent-preserving union; no judge expectations changed. Private menu texture-binding extraction has frozen native behavior, five caught mutants and rebuilt closure; review/journeys remain pending. Platform save adapter review closes four named files separately; no new OS failure-parity claim.
* Whole save IO/UI/audio/resource ownership, remaining Session/renderer migration and the exhaustive campaign stay open. No actor/GPU/N3b/story/gameplay 63 FPS or new physical controller qualification. No push.

### 2026-11-01 — Menu texture binding owner integrated and qualified

* Qualified-corpus make -j10 gate exits 0; menu-texture-owner-gate.json records the actual counts, one inherited filesystem skip, smoke 120, R1–R4, three native menu/save journeys and sixteen startup comparisons. STATUS regenerated.
* MenuTextureBindings owns stable imported lists, regular aliases, catalog/Japanese bindings and readiness. Actual Session/TitleScene callers forward; regular storage and GPU ownership remain separate. Ordered failures and original error literals are preserved.
* Independent review 06c7a02 approves with one corrected literal. Frozen native observations, five caught mutants, original menu 1,401/regular 609 cases and fresh menu 701 cases are exact; rebuilt native closure and private native journeys pass.
* Explicit module policy retains exact member/source review, nested evidence and limits; nine bounded modules reviewed. Inventory remains exhaustive and overwhelmingly open.
* RegularResources is independently approved privately with native closure, 55 observations, six mutants and 3,010 fresh original comparisons; actual journeys/integration remain pending. Whole renderer/resources/Session and complete refactor remain open. No gameplay or new controller claim; no push.

### 2026-11-01 — Shared math and character resource ownership qualified

* Qualified-corpus make -j10 gate exits 0. character-math-gate.json records actual program/test counts, one inherited filesystem skip, smoke 120, R1–R4, three native menu/save journeys and sixteen startup comparisons. STATUS regenerated.
* CharacterResources owns all five character texture fields with fixed identity and live borrowers. Metadata copy and later constructor-body binding stay in order; 25 observations, six compiled faults, original consumers and final 4,096 loader / 2,208 preview cases qualify the bounded owner. Gamma retains all 498 FP partial identities.
* Shared Ninja length preserves both typed and raw retained returns, load/sum/store order and flags. All 17 Main consumer streams/reports and full boundary/partial identities match; original Sonic fixture stays unchanged. Post-review 8,864 cases have zero value mismatches and 6,834 FP partials; event/reaction failures remain inherited.
* All 943 protected inputs pass. Module evidence splits at the existing 2 MiB cap, preserving every ordered record; independent review 7371ece approves. Asset-contract review closes 11 header modules, leaves Gamma migration and selection playback review open.
* Earlier gate attempt exited 2 on stale table evidence; immutable source/declaration/consumer revalidation fixes that evidence without exemptions. Music ownership, PE image and guest heap packets are separately reviewed privately; integration remains pending.
* Whole renderer, player, audio, resources, Session and complete campaign remain open. No actor/GPU/N3b/story/gameplay 63 FPS or new controller qualification; no push.

### 2026-11-01 — Bounded ExecutableImage packet, Root integration pending

* Complete executable_image header and implementation are structured C++; final mapped relocation headers cannot consume absent entries. File, section, RVA, string, target and IAT bounds reject malformed or wrapping inputs explicitly.
* Fresh unchanged source passed 65,630 valid checks before rewriting; the synthetic LB-1 case failed as expected because the old implementation accepted it. Candidate contract and edge suites pass, including every raw-file truncation, ASan/UBSan and six caught compiled faults.
* Additional exact-base edge checks and the unchanged real model-DLL unit pass against base and candidate. Two registered asset-free Make targets build and run. Evidence and complete hashes are in docs/packets/executable-image/PACKET.md and SUMMARY.json.
* Source is fc4be98; registration is a separate judge commit. The inherited 943-entry manifest remains untouched; all 53 raw corpora are absent locally and must be restored before Root seals a parent-preserving union.
* No full gate, guest/HLE integration, journeys, delegate, Main write or push. Root fresh review, inventory reconciliation, integration and composite qualification remain pending. Other loader modules and whole campaign conformance stay open.

### 2026-11-01 — Music scheduling and reference foundations qualified

* Qualified-corpus make -j10 gate exits 0; music-reference-gate.json records actual program/test counts, one inherited filesystem skip, smoke 120, R1–R4, three native menu/save journeys and sixteen startup comparisons. STATUS regenerated.
* One typed track owner serves native scheduling and guest reset routing. Six legacy owning optionals and duplicated reset stores are gone. Availability stays in the guest adapter, raw storage access is private, and all 64 masks/high-bit/reimport/earlier-later failure cases remain exact. Manager deletion preserves real_previous_song; PCM still borrows its original initialization word.
* Seven complete Main streams, the full 300-case reset contract and all 270 title FP partial identities match baseline. Music retains 1,299 full executions plus two bounded prefixes; fresh music has 2,500 full plus one prefix and voice 5,888 exact. Historical 24 and new 12 compiled faults remain caught.
* Complete PE image and synthetic guest heap modules are independently approved. Valid byte/trace contracts, malformed bounds refusal, sanitizers, compiled faults and actual Main import/DLL/heap consumers pass. This does not prove Windows allocation or loader parity.
* All 946 protected inputs pass. Reviewed MPEG utility and queued module dispositions await integration; animation and task judge packets establish prerequisites before their source rewrites. Whole renderer/player/audio/resources/Session and complete campaign remain open. No gameplay or new controller claim; no push.
### 2026-11-01 — MPEG timing readability packet, Root review pending

* Complete mpeg_timing header and implementation are readable named format and packet steps. Source 537691b preserves the API, MPEG subset, errors, integer truncation and HleDshow timing assumption.
* Fresh pre-source existing unit and 30,657 synthetic full byte/result observations pass. Current output is byte-identical across 7,774,713 bytes; actual HleDshow transcript is identical across 10,873 bytes and all eight rates. The read-only RE-US.MPG unit remains unchanged.
* Ten compiled faults are caught by the frozen contract; ASan/UBSan passes. Pinned support archives qualify an additional immutable-old/current consumer replay after concurrent Main support rebuilds; this replay is explicitly retrospective.
* Separate judge commits add two registered tests with direct source dependencies. All 946 protected paths check; all 945 base paths and 53 raw inputs survive exactly. No gate, journeys, delegate, Main write or push.
* docs/packets/mpeg-timing/PACKET.md records hashes, commands and limits. Root independent review, holdout, inventory reconciliation, integration and combined gate remain pending. No native movie, Windows splitter, whole Loader or campaign closure claim.

### 2026-11-01 — MPEG and foundation integration qualified

* Qualified-corpus make -j10 gate exits 0 at 8c9f540: 290 native programs, 450 Python tests, one inherited filesystem skip, smoke 120, R1–R4, three native menu/save journeys and sixteen startup comparisons. mpeg-foundations-gate.json records the actual result; STATUS regenerated.
* Complete MPEG timing module retains 30,657 development and 4,096 final full observations, actual HleDshow output, ten compiled faults and sanitizer evidence. Main unit, contract and consumer pass. This is reference timing utility qualification, not Windows splitter parity.
* Initial values, actor-current and shared frame/mode reviews retain explicit module boundaries. Native mode forwarding/services and broader ownership remain open. Existing FP partials and failures retain their prior identities and verdicts.
* Animation judge foundation is accepted after narrative correction; the coherent animation source migration runs in its own packet. Scheduler lifecycle judge review 00e9934 accepts its bounded foundation; scheduler source rewrite, final cohorts and integration remain pending. No whole renderer/player/Session/campaign closure, gameplay or new controller claim. No push.

### 2026-11-01 — Accepted scheduler judge foundation integrated

* Review 00e9934 accepts the bounded before-source scheduler foundation. Main carries the four full stream ledgers, historical exclusions, source/dependency bindings, fourteen scheduler and three bridge compiled fault receipts, and two registered contracts. Scheduler source and reserved holdouts remain unchanged.
* Both new contracts build and run on current Main: twenty scheduler and seven actual bridge observations; the callback-lifetime regression also exits zero. All 955 protected inputs are the exact reviewed parent union with additive registration. Inventory and hygiene checks pass.
* The strict prerequisite baseline checker exits one on the two independently qualified MPEG files; all scheduler anchors match. task-judges-parent-union.json records that limit, the corrected command-path typo and exact hashes. No full integrated gate or whole Task/player/campaign qualification is claimed here.

### 2026-11-01 — Scheduler foundation integration gate qualified

* Qualified-corpus make -j10 gate exits zero at 353d528: 292 native programs, 450 Python tests, inherited filesystem skip, smoke120, R1–R4, three native menu/save journeys and sixteen startup comparisons. task-foundation-gate.json records the actual result; STATUS regenerated.
* Both added scheduler/bridge contracts run in the gate. All 955 protected inputs remain exact; original lifecycle inactive boundary and six delete exclusions are retained. This accepts judge integration, not the scheduler source rewrite or final cohorts.
* Animation source migration remains isolated. Save IO/frame judge foundation and complete input-policy review are complete packets awaiting Root acceptance/integration. Mode forwarding/diagnostic coverage is in a separate judge packet; no gameplay source changed. Existing FP partials and known failures remain bounded.
* Renewed storage audit is accepted with no SADX transfer: all pinned/current evidence and the unknown-provenance small export stay local. Continue the complete refactor; no campaign closure or new gameplay/controller claim. No push.

### 2026-11-01 — Mode and save judge integration qualified

* Qualified-corpus make -j10 gate exits zero at 7d1cf6c. mode-save-judges-gate.json records actual program/test counts, inherited filesystem skip, smoke120, R1–R4, three native menu/save journeys and sixteen startup comparisons. STATUS regenerated.
* Both save enforcement review gaps are corrected and independently accepted: packet directory aliases fail before helper filtering; writer captures require all 39 ordered complete scenarios. Valid writer observations and full original rows remain byte-identical. All 1,266 protected inputs verify, including every inherited corpus and newly recognized unit/helper body.
* Actual Main mode comparison retains 24,000 cases, 252 paths, zero mismatches and every full diagnostic word. Four new mode/save contracts and nineteen focused checks pass. Source conformance of the two native forwarding modules is independently bounded; whole Mode/Session and source save migration remain open.
* Input-axis source candidate preserves all 109,056 records, 93,104 FP partial identities and 327,680 native fault/alias cases; further qualification is pending. Animation reviews found one reference-constant regression, now corrected in its isolated candidate with 252 exact compatibility observations; default-cohort reruns, review and integration remain pending. No whole campaign or gameplay/controller claim. No push.

### 2026-11-01 — Complete input-axis module qualified

* The two-file axis module now names exact calculations and ordered publications. All five direct consumers retain the API and layout. Output optionals still mean reached stores; no owner, hidden deadzone or arithmetic policy changed.
* Actual Main preserves 109,056 full records and all 93,104 FP partial identities. The native alias/exception contract retains 327,681 cases; final original holdout has 8,192 value-exact cases and 7,408 FP partials. Pad retains 1,044 records and 300 FP partials. Eight valid faults are caught; the earlier survivor and retrospective old-source augmentation remain explicit.
* The isolated native app and force-load closure build without reference/game inputs; all three native menu/save journeys pass. Provenance, layer and owner checks pass. All 1,268 protected inputs remain accounted for.
* Qualified-corpus make -j10 gate exits zero at db2f158. input-axes-gate.json records actual counts, inherited skip, smoke 120, R1–R4, native journeys and sixteen startup comparisons. The earlier stale coefficient receipt failure stays recorded; its unchanged seven-word producer was revalidated before this run. STATUS regenerated.
* Animation source is reviewed, but consumer final qualification stopped on an original null-player fault. Exact diagnostics now show original/native boundary 49aa50 correspondence; no exception or Source change was made. Observer repair, positive composition, lineage activation and integration remain next. Prepared scheduler/save source migrations follow this checkpoint; whole campaign remains open. No push.

### 2026-11-01 — Reset debt reconciled; animation observer corrected

* Main reconciles the six-file reset/cleanup review: two cleanup files conform within their bounded native purpose; four legacy reset files remain migration debt. Twenty-one inventory tests pass. No behavior changed.
* The inventory generator now has explicit judge protection. Seventeen focused checker tests pass, including changed/missing/aliased generator refusal. All 1,269 protected inputs verify; 1,266 inherited hashes remain unchanged, with two evidenced checker/test changes and one newly protected generator.
* Animation's bounded observer review found missing imported dependency pins and unproved return classification. The isolated packet now checks all four frozen content inputs and 372 immutable Python helpers before imports, proves actual STOP or established-stop PC, and passes nine focused tests. No remaining reserved consumer input ran. Real Sonic updater/startup and two-player Gamma composition evidence remains valid; fresh review is next.
* The last green integration gate remains source db2f158. This later judge correction, animation lineage, product integration and final gate remain pending. Prepared scheduler/save source migrations follow this front; the complete campaign remains active. Storage stays idle. No push.

### 2026-11-01 — Shared animation and retained source lineage integrated

* Qualified-corpus make -j10 gate exits zero at bcf4846. animation-lineage-gate.json records 302 native programs, 512 Python tests, one inherited skip, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. STATUS regenerated.
* Typed content and one shared animation algorithm serve native/reference bindings. Actual Sonic legacy/typed updater and startup attachment plus two-player Gamma table ownership retain canonical identities and ordered failures. PSetMotion, playback and teardown remain explicit unfinished behavior.
* All 1,024 frozen consumer inputs are accounted for without rewriting the original exit-1 attempt: prior case 0, then 312 original returns, 510 established stops and 201 bounded fault contracts. Startup retains all 1,024 FP partial identities across the original and revised observations. Completed table/motion/blend cohorts were not replayed.
* Strict reviewed lineage retains both removed paths and their original findings. The decoder move is reference infrastructure, with no game-rewrite credit. Stale whole-module header claims were reopened; prior findings remain preserved. All 66 inventory tests and 1,310 protected hashes pass. Scope is 4,053 current paths plus two historical records, not a completion percentage.
* Preflight corrected missing legacy test linkage and a stale Sonic dispatch proof without changing targets, tolerances, allowance rows or expected values. Source-only native closure, merged consumers, journeys and provenance pass. Canonical animation reports still need refresh from Main probes before final metadata qualification.
* The complete refactor remains active. Next is the prepared save IO/frame or scheduler source migration after this integration checkpoint; the independently reviewed SSE packet remains separately qualified, with reserved cohorts unrun. No new gameplay, native N3b, physical-controller or gameplay 63 FPS claim. No push.

### 2026-11-01 — Complete scalar SSE module qualified

* Qualified-corpus make -j10 gate exits zero at 4a15871. sse-readability-gate.json records the actual native/Python counts, inherited skip, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. STATUS regenerated.
* Both complete SSE files have independent standards/fidelity approval. Named classification, operation, finishing and commit steps retain thread checks, exception priority, NaN/DAZ/FTZ, rounding, retained outputs and scoped SoftFloat state. Header/API/layout and host fenv behavior remain unchanged.
* Five complete Main streams match the immutable before-source bytes and every inherited failure/partial identity. Original native SSE and precise-axis digests match. Fresh reserved scalar 312,112 cases and native 1,244,160 observations match old/current completely; their inputs and prior development cohorts remain separate.
* Default SSE retains 5,076 value failures and 232,720 status disagreements; fresh scalar retains 5,098 and 232,280 classified disagreements, with no unclassified difference. Axes' 93,104 and pad's 300 FP partial identities stay partial. No hardware or Windows parity claim.
* Source-only native app/force-load closure, input consumers and all three native journeys pass. All 1,319 protected inputs verify; the unchanged rounding table and inventory are reconciled. Save list/frame Source is independently accepted after its named-state correction; reserved final qualification is next. Whole campaign remains open. No push.

### 2026-11-01 — Save list and shared frame Source packet

* Packet branch packet/save-list-frame-source starts at pinned Main a799c518. Source a77dd95 migrates both complete modules and their list, writer, confirmation, display, Session and reference scheduling consumers. Session keeps one list; native and reference paths share one live frame policy.
* Ten unchanged original judges preserve all 9,314 defined case records. The 688-case loop stream and both complete native contract streams match their fresh baseline and historical proof. Controls retains exactly 938 FP partial identities among 2,438 cases, strict exit 1 and zero value mismatches.
* All 39 ordered writer captures match original instructions. Nineteen valid compiled faults are caught; initial setup and compile failures remain nonkills. Five existing units and the new sentinel/reentry contract pass, including old-frame behavior checks.
* Serial registered builds compile all 11 affected consumer objects. Guest-free module contracts link and run; layers, owners, readability and hygiene pass. No full product link, journeys or gate is claimed.
* The packet records all 660 Source hashes and an unsealed nine-change/three-addition protected-input delta. Fifty-three ignored corpora were copied hash-exact from local Main. No global inventory or manifest refresh, Main write or push.
* Reserved final cohorts remain UNRUN. Root owns independent review, final qualification, current parent protection union, actual product/reference closure, provenance/table/inventory reconciliation, journeys and full gate. Unrelated legacy interpreter and Windows parity limits stay open.

### 2026-11-01 — Save list and shared frame integration qualified

* One Session list now has explicit payload identity; native and reference frame scheduling share the same live policy. Both complete modules have independent standards and fidelity approval. Broader Session and the legacy GameLoop interpreter remain open.
* Main retains all 9,314 default save cases, 688 loop records, 39 ordered writer captures and both complete native streams. Fresh reserved cohorts preserve defined outputs; all 938 inherited default Controls FP partial identities remain partial.
* The source-only native app and force-load closure build; three actual menu/save journeys pass. All 1,323 protected inputs and 66 inventory tests verify. Warning task contracts remain explicitly unrecovered.
* Qualified-corpus make -j10 gate exits zero at dc1771c: 304 native programs, 512 Python tests, the inherited filesystem skip, reference R1–R4, three native journeys and sixteen startup comparisons. STATUS is regenerated from save-list-frame-gate.json.
* Next is the prepared Task/TaskWork source migration, carrying scheduler, arena and actual native/reference consumers under the accepted lifecycle judges. No new gameplay, Windows parity or whole-campaign completion is claimed. Storage stays idle. No push.

### 2026-11-01 — Shared D3D8 capability record readability packet

* Both complete capability files name the wire fields, masks and little-endian writes. The unchanged record remains an explicit reference-GPU assumption; no Windows capability capture or new device policy is claimed.
* Seven frozen capacity/null observations preserve all 212 wire bytes, output guards and the complete 214-byte diagnostic. The existing exhaustive unit passes before and after; three valid compiled faults are caught.
* The actual guest adapter/device COM test passes with the fresh caps object, including original mipmap consumer checks. Layers, owners, readability, constexpr classification and profile checks pass. Task ownership and native shipping sources are untouched.
* Fresh independent review, one-probe manifest registration, canonical inventory and the coherent Main integration gate remain pending. No full gate or broader renderer/campaign closure. No push.

### 2026-11-01 — Capability and task-judge integration qualified

* The complete capability module names its wire fields and preserves all 212 record bytes and the 214-byte diagnostic. Both reference consumers retain the explicit uncaptured-GPU assumption. The unchanged wire/guest COM tests and three compiled faults pass their bounded checks.
* The task capture comparator now proves complete ordered ledgers before equality. Fifteen focused regressions and an independent review cover empty, truncated, duplicated, reordered and independently unequal captures. New task generator/observer helpers still require complete adequacy review.
* Qualified-corpus make -j10 gate exits zero at 1372ef2: 304 native programs, 539 Python tests, one inherited filesystem skip, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. All 1,329 protected inputs verify. STATUS is regenerated.
* Task source 72d0e83 remains private and has bounded standards approval for four engine files. Its final compilation, complete streams, fourteen scheduler and three bridge faults, fidelity review, reserved checks and integration remain pending. Earlier runtime receipts apply only to 78702db.
* The Task worker's compute hold is released immediately for that final qualification. No further tiny utility gate will preempt this primary source migration. The next system will follow reset/renderer/queue/Sonic ownership prerequisites. Whole campaign and gameplay frontier remain unchanged. No push.
### 2026-11-01 — Task scheduler and arena Source packet qualified

* Both complete engine modules now have semantic operations, canonical scheduler and allocation ownership, explicit native thread defaults and narrow reference encoding/diagnostics. Root standards recheck accepts Source 72d0e83; broader player modules remain open.
* Four complete default ABI streams match immutable bd22ee4 byte for byte. Original work retains 16 sequences / 4,890 operations; lifecycle 19 / 2,316; display 236 comparisons; delete 244 / 250 with the same six exclusions. Inactive 401000 is a stop, not a return.
* All 23 focused/borrower units and five real reference consumers pass. Native app, force-load and closure pass; all 20 changed Source borrowers and 18 direct probes have compiler dependency evidence. Fourteen scheduler and three actual bridge faults compile and are caught.
* Original scene logic retains all 800 outcomes. Old/current startup, auxiliary and collision observation reports match fully; collision keeps strict exit 2 and all 6,462 FP partials with zero value mismatches. Startup/auxiliary strict/full limits remain explicit.
* Full helper/test review scope and exact local recipes/artifacts live in docs/refactor-inventory/packets/task-ownership-source/PACKET.md. Initial setup failures, including an unwanted controller dependency rebuild, remain documented; corrected final execution stayed at -j2.
* No reserved inputs, full gate, Main write, push or global manifest/inventory refresh. Root owns fidelity review, reserved qualification and integrated closure/journeys/gate. The next requested source system is full legacy reset/queue/Sonic ownership.

### 2026-11-01 — Canonical Task ownership integrated and qualified

* One shared implementation serves native and reference worlds; each world has one TaskScheduler and TaskWorkArena owner. Explicit native defaults and reference-only availability, pointer encoding and diagnostic conversion replace mixed transport. Both complete engine modules have independent Standards and Spec approval; all current consumers are carried together.
* Exact Source 72d0e83 is merged at c94ef72. Main passes 29 focused and actual Bridge/NativeGame/save-warning programs, 16 registered affected oracles, clean source-only app/force-load closure, and three connected native journeys. Existing FP partials remain partial.
* Final reserved native preservation is independently accepted: work 8, lifecycle 18, display 556 and deletion 563 complete ABI records match immutable old. Deletion case 207 remains source FAIL with eleven word differences and seven unchanged exclusions. Both earlier original exit-1 attempts remain failed; no new exclusion or source fix.
* Full make -j10 gate exits zero at bf61403: 306 native programs, 607 Python tests, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. Its seven Python skips are retained honestly; the qualified complete Python supplement on the same revision passes with only the inherited volume-alias skip. STATUS is regenerated from task-owner-gate.json.
* All 1,333 parent protected paths remain; 51 reviewed changes and two tests produce 1,335 verified inputs, with no frozen binary changes. Table classifications retain all 13 open instruction-table migrations. Setup mistakes and rejected launches remain separate receipts, not passes.
* Next is a complete legacy reset/queue/Sonic ownership system chosen from its actual prerequisites, beginning with the prepared reset/cleanup context. Unrecovered behavior, broader player/renderer/Session work and the exhaustive campaign remain open. No new gameplay, Windows parity, gameplay 63 FPS or push.

### 2026-11-01 — Complete refactor paused at the user's request

* Implementation is paused, not complete. Task ownership is integrated; the last full green gate is bf61403, recorded by task-owner-gate.json: 306 native programs and 607 Python tests. The same-source qualified Python supplement leaves one inherited skip. Source fidelity case 207 and other inherited failures/partials remain open.
* Reset source work is not merged. Its baseline and complete scope/setup are committed through 6255cc6. The reset delegate was cancelled and is terminal interrupted with no active run; its clean packet/reset-owner-source worktree remains at 6255cc6 in t3-6a2279e4. No Source WIP needed committing.
* All task-owned builds, oracles and gates are already terminal; no provider job was running. Existing artifacts and packet branches are retained. No new tests, recovery, cleanup or Source lane is authorized during this pause.
* Resume only on the user's explicit instruction, beginning with the pending complete reset/cleanup leaf and frame/editor owner scope. The advisor owns pushing Main; this agent does not push.

### 2026-11-01 — User requested complete session shutdown

* Goal is paused, not complete. No further implementation, tests, cohorts, storage work or automatic continuation is authorized until explicit user resume. The advisor disabled the recurring review job and owns publication; this agent does not push.
* Main retains integrated Task source; last actual green gate remains bf61403 (306 native programs, 607 Python tests), with its separate qualified Python supplement and one inherited skip. Existing source FAIL 207 and FP partials remain open.
* Unmerged reset work is saved clean on packet/reset-owner-source at a27ef4064d7e27deb70b43e59b9a3f6a3573b0fb in /Users/burbujamc/.t3/worktrees/sadx-macos/t3-6a2279e4. Production reset Source is 744d313; complete packet, development evidence, frozen inputs, prior scope and all review reports are committed. No tracked WIP remains.
* Reset Source has bounded Standards/Spec acceptance. Final collector Standards passed, but adequacy review 57b24c9 requests four corrections; ROOT-FINAL-ADEQUACY-REVIEW.md is preserved in the packet. No correction or reserved admission ran during shutdown. All eight reserved vectors remain unconsumed; admission and execution directories are absent.
* task_cancel was issued for all six current implementation/review task IDs; all returned terminal completed. No task-owned build/oracle/provider job or fake guard process remains. Completed results and ignored raw artifacts are retained.
* Future explicit resume must address collector findings, obtain fresh adequacy review and distinct admission, then perform reserved qualification, retained lineage/protection/inventory reconciliation, source-only closure, native journeys and a coherent gate. No private Source was merged into Main for publication.

### 2026-11-01 — Native delivery review and renewed direction (N3b, no gate)

* Three Sol medium/priority audits inspected actual caller chains, readability/throughput and upstream reuse. Root checked the source and primary upstream documentation. Existing native menus/saves, renderer and Task foundations remain useful; CharacterSelect actors and story gameplay remain incomplete.
* ADR-0010 records the user's renewed direction to pursue readable code and game results together. It replaces the exhaustive-refactor scheduling prerequisite; scope, fidelity, licence and route acceptance are unchanged. GOAL section 6.1 assigns disjoint Gamma setup, Sonic controller and preview action/motion packets with Root-owned integration.
* Current native app build check exits 0 (up to date). Normal input with isolated saves stops at native_gamma_load_setup_resource at frame 1332, exit 1. Inspected image remains outgoing title; no completed actor frame. Receipt: reference/production-integration-20261101/native-route-review.json. Prior frame 1382 evidence retains its different input schedule.
* No game implementation, existing judge or tolerance changed. No full gate, oracles, mutants, clean source rebuild or new hardware test ran. Last actual full gate remains bf61403; existing failures and partials remain open.
* Reset packet stays preserved and unmerged; its four adequacy findings and eight unconsumed reserved vectors are unchanged. Schedules and storage work remain stopped. Next: Sol workers prepare bounded source packets; Root reviews and integrates toward a real N3b journey.

### 2026-11-01 — Preview action and motion candidate (no gate)

* packet/preview-actions-native recovers the actual preview input/action queue order, motion byte setter and six borrowed tail publications. Existing upper preview behavior is unchanged; runtime bindings remain Root-owned.
* New original comparison: 3,837 development and 6,837 final holdout cases pass exactly; 7 of 7 action mutants are caught. Unchanged upper preview: 3,608 development and 5,608 holdout cases pass strictly. Direct source-only scheduler/owner lower-stop test passes.
* Readability, layers and unique legacy owners pass; profile has zero UNHANDLED overlaps. Stock provenance needs the proposed CharSelActionTails symbol row. Shared registration/judge files were intentionally untouched.
* reference/packets/preview-actions-native/PACKET.md supplies exact bindings, texture identities, source evidence, checks and remaining EV_SetAction/event-owner seams. No event engine, actor/render completion, visible N3b progress, full gate or app run is claimed; inherited failures/partials remain open.

### 2026-11-01 — Preview action observation corrections (N3b, no gate)

* Independent review accepted the bounded core but found retained-tail, argument and registered/captured-player observation gaps. Root fixed only probes, the new oracle and its focused tests/mutants; game source/header match 4914274 byte for byte.
* Exact texture identity and speed bits, nonzero old tails, eleven-node chains, callback list replacement/invalidation and distinct Miles primaries now compare against original execution. All 3,837 development and 6,837 holdout inputs remain unchanged, with 176 additions each.
* Expanded development 4,013 and retained holdout 7,013 pass; all seven original plus six new mutations are caught. Scheduler lower-stop/task-reentry test preserves old tails. Whitespace/input preservation checks pass.
* One initial unit link included unrelated upper-preview source without its numerical dependencies and failed; the corrected focused recipe passes. Original reports remain intact; review-corrections.json records the supplement.
* No new game behavior, app run, full gate or N3b completion. Imported texture binding, event ownership and native lower calls remain open. Fresh correction review and Gamma packet review precede integration.

### 2026-11-01 — Reviewed preview core integrated (N3b dependency, gate pending)

* Accepted preview source 4914274 and observation correction 5fed722 are integrated as 9628635/580f787. Independent correction review 9b7bbaee closes all three P2 findings; native event queue and app bindings remain open.
* Source 2b0953a adds native build membership and the tail symbol. An equivalent ActionTail alias and explicit initializer satisfy the existing GLOBAL declaration grammar; no checker or behavior was changed.
* Actual Main unit, native app build and force-load closure pass. Original comparison rerun on the integrated probe passes all 4,013 cases; provenance/layers have zero violations, readability zero regressions and profile zero UNHANDLED overlaps. Thirteen mutants and 7,013 retained holdouts remain the reviewed packet evidence; they were not rerun for declaration syntax.
* Initial provenance failure and system-Python missing-Unicorn setup failure are recorded in preview-actions-admission.json; corrected checks pass. New unit/probe/oracle and report registration preserve all parent protected inputs. Refactor inventory remains open and is regenerated for tracked scope.
* Full gate, new native journey, event engine, menu cancellation and N3b completion remain pending. Gamma setup review and the real event-action queue are next; existing Sonic rewrite continues.

### 2026-11-01 — Gamma setup reaches the material boundary (N3b dependency, gate pending)

* Reviewed setup and observer correction are integrated, preserving Main's unrelated PACKET.md. Source 024715a binds one Session sprite registry, stable PlayerSystem setup storage and the real E102EFFECT list. Missing setup assets remain an explicit stop; source pointer mutation remains live.
* The same normal-input schedule now registers one setup sprite and stops at native_gamma_shared_material_binding at frame 1332, exit 1. The inspected outgoing-title image is unchanged. gamma-setup-native-frontier.json binds the actual source diff, binary and run; this is not a complete actor frame.
* Native app and force-load closure pass. Existing missing-setup Gamma/weld/animation tests pass, and a new real setup path checks canonical texture/definition/arena/count, duplicate loading and source-null mutation. A compiled wrong-registry integration fault is caught.
* Four new native programs (resource test also run with synthetic input) and five Python tests pass. Integrated setup 848 and constructor 1,136 original cases pass; Gamma 1,422 cases retain zero value failures and all 498 FP partials, strict make exit 2. Source/schema/static checks have zero violations.
* Full gate, clean source export, native actor animation/rendering, shared sprite cleanup and N3b acceptance remain open. Source and tests remain separate commits; no tolerance or old missing-resource expectation changed. Next: integration review and gate, then shared mutable materials.

### 2026-11-02 — Preview and Gamma setup qualified (N3b dependency, full gate)

* Independent integration review 06ab54ba accepts canonical Gamma ownership/bindings. Full make -j10 gate at 7bcfd78 exits 0: 311 native programs, 612 Python tests, reference R1–R4, three native menu/save journeys and sixteen startup comparisons.
* The gate's seven Python skips remain recorded. A same-source six-test qualified-raster supplement passes with zero skips; the inherited volume case-alias capability remains skipped. No repeated full Python suite is claimed.
* A clean source archive contains no original EXE/DLL or prebuilt game objects; all maintained and numerical code rebuilds. Only pinned SDL3/libusb is reused. Native app and force-load closure pass, and normal input reaches the same material boundary at frame 1332 with one setup sprite and identical inspected title image.
* Gate, raster and cold-build receipts are under reference/production-integration-20261102. Gamma retains all 498 FP partials and strict exit 2; other inherited failures remain open. No complete actor frame, N3b, gameplay cadence or new hardware claim.
* Next is shared mutable material ownership and real Gamma material binding. Event-action candidate b05ab74 and Sonic controller candidate 0aefb44 remain under independent review; neither is integrated. Reset reservations and stopped schedules/storage remain unchanged.

### 2026-11-02 — Candidate reviews and dependency-cache recovery (no new gate)

* Event-action source received bounded acceptance; Root corrected witness formatting and added nonzero primary sentinels in private packet f44cd4a. Expanded 3,260/5,260 comparisons and eight mutations pass, with all prior inputs preserved.
* Sonic review found same-record physics replacement changed captured identity. Root corrected prefix annotations at c3998a4; the worker returned source correction c583076/head 80e4045 with focused scope witnesses and preserved default/extra observations. Fresh review is pending.
* Material candidate 4116566 reports the next effects boundary but remains unmerged pending review. Its first build modified four Root libusb cache files through a shared symlink. Root preserved those incident copies and restored the files from retained Root build/source outputs; SDL runtime bytes stayed unchanged during repair.
* controller-cache-recovery.json records exact paths/hashes and limits. Worker guidance now requires local dependency copies and the make old-header option. No Root game source or assets changed in this incident; no new hardware qualification is claimed.
* Last actual full gate remains 7bcfd78 (311 native programs, 612 Python tests), with the separately recorded raster and cold-build supplements. Main still stops at the material binding; no new N3b claim.

### 2026-11-02 — Native preview event calls connected (N3b dependency, gate pending)

* Reviewed event source b05ab74/correction f44cd4a are integrated as 2509a3e/9b2e253. Source 8a1427d binds Session-owned event identities and persistent preview tails, real input/action callbacks and source motion selection. Existing actor stops remain.
* A new imported-assets witness runs real PInitialize for six players, preserves the same 124-byte event owners, queues real imported actions and checks exact six texture identities, secondary modes, Miles counter masking and retained tails after cleanup. It and the existing composed event program pass.
* Main native app and force-load closure pass; the integrated default oracle passes all 2,760 cases. A compiled first-list-for-all texture mutation fails the actual binding assertion. The larger 3,260/5,260 comparisons and eight faults remain reviewed packet evidence.
* Original native frame validation still stops earlier at the material binding; event execution is not yet established in a complete app actor frame. No new gate or N3b claim. TaskWork's current module classification remains open for integration review; its old qualified evidence and case 207 failure remain intact.
* Source/test registration and finite save-warning metadata rebinding are recorded separately. Next: independent integration review, then combine accepted material/event work and run a coherent gate.

### 2026-11-02 — Shared materials integrated with preview events (N3b dependency, gate pending)

* Independently accepted material source 4116566 is integrated as fb0bcb2/17c5a0a/013c2ed. Gamma and the actual renderer borrow one stable mutable array per imported identity; prior event integration review a2d19476 also accepts current TaskWork coding conformance, separately from its old fidelity limits.
* Actual Main native app and force-load closure pass. The same normal input now reaches native_gamma_initialize_effects at frame 1332, exit 1, with one setup sprite. The outgoing-title image is unchanged; this is not a completed actor frame.
* Existing Gamma, weld, animation, asset, setup, model and event witnesses pass. Initial model-binding invocation omitted its second argument and failed; only that invocation was corrected and rerun. Original renderer 2,427 cases retain zero value failures and 172 FP partials; Gamma 1,422 retains zero value failures and 498 FP partials. Both make targets exit 2.
* Source and judge adaptations remain separate. The fixture prerequisite and retained current reports are registered; material-event-integration.json records exact attempts and limits. No new combined gate, cold export, N3b or hardware qualification is claimed.
* Next: integrate the accepted corrected Sonic controller against this tree and recover the actual reached effects cluster. Preserve the earlier libusb incident/recovery receipt and use isolated dependency copies.

### 2026-11-02 — Reviewed Sonic integration and protection restoration (gate pending)

* Accepted corrected Sonic source 80e4045 is connected through the actual TitleScene callback in Main source commits 5ae6c59a/fb5e8752. The canonical event binding captures primary identity and keeps action head separate from path.
* Independent integration review a5d1af28 found no blocking source defect but rejected 53 removed binary-evidence protections. Root verified every retained file against Main's original hash and restored exactly those entries; all other candidate hashes remain unchanged.
* The unchanged judge checker now reports 1,378 protected files and zero violations. sonic-judge-protection-restoration.json records every restored identity and the original candidate evidence. No artifact regeneration or reserved execution was used.
* Candidate verification retains 58,992 default and 3,072 extra exact observations, 2,840/2,172 inherited FP partials, eleven affected programs and ten mutation checks. These are reviewed packet results; Main's combined gate is pending.
* Actual normal input still stops at Gamma effects, frame 1332, before Sonic. Editor, Sonic animation, model/common-tail and other actors remain open; no completed actor frame or N3b claim. Next: Root preflight, Gamma effects integration and a coherent gate.
* Main preflight at fe42a378 passes the native app build, force-load closure, make check and both actual callback/ownership programs. sonic-root-preflight.json retains commands, hashes and exact limits; the last full gate remains 7bcfd78.

### 2026-11-02 — Gamma effects initialization integrated (coherent gate next)

* Standards review 7e04ef7d and fidelity review 241ba1c8 accept the bounded initialization. Root named the three known flag masks, preserving their values and evaluation order, and integrated source as e8f58f38 with the separate diagnostic adaptation b464aaad.
* Main's actual normal-input app now reaches native_gamma_set_motion at frame 1332, exit 1. The inspected image remains outgoing title. E102HIT frames borrow list 6/4; the real particle task and arena buffers use existing owners.
* Native app/force-load closure, four focused native programs and make check pass. The unchanged original comparison has 1,145 cases, zero value failures and exactly the same 559 individual FP partials. All seven compiled mutations remain caught.
* Inherited Gamma regression summaries preserve counts, not per-case partial observations; no stronger identity claim is made. Particle update/display/destruction, Gamma release, actor rendering and N3b remain open.
* Source-list conflict resolution retains both Sonic and effects entries. New registrations preserve every old judge path, including the 53 local corpus protections. gamma-effects-integration.json records the current checks and limits.
* The animation worker cleared its build slot. Next is the serialized combined full gate; last recorded full gate remains 7bcfd78 until that succeeds.

### 2026-11-02 — Combined native actor foundations gate passes

* Full gate at daa443e4 exits 0: 320 native programs, 617 Python tests, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. Its seven reported skips are preserved.
* A separate same-source run passes all six qualified offline raster checks, with no skips. Only the inherited volume case-alias capability remains skipped across these checks.
* A fresh git source export builds all maintained native/numerical objects and passes force-load closure without original binaries or prebuilt game objects. Only copied public SDL3/libusb products are reused.
* The clean app reaches the same native_gamma_set_motion stop at frame 1332, exit 1, with identical outgoing-title image. This certifies a connected dependency checkpoint, not a completed actor frame or N3b.
* native-actors-integration-gate.json, native-actors-qualified-rasters.json and native-actors-source-only.json preserve exact commands, hashes and limits. STATUS is regenerated from the real gate.
* The Sonic animation worker's build slot is released. Next: real Gamma motion/pose consumers, Sonic animation integration and remaining actor lifecycles, retaining all inherited failures and explicit unknowns.

### 2026-11-02 — Sonic animation owner wired on Main (focused qualification)

* Both asset reviews and current-tree integration reviews 9fd1a62f/f90358e8 accept the bounded changes. Main wiring bb2f7fd7 installs one stable owner and borrows its table/resources for the actual callback invocation.
* Metadata import leaves the combined 3,328-record pack byte-identical. The 149 export declarations retain four loaded, three null and 142 unavailable entries; all 147 table rows remain canonical.
* Main native app/force-load closure, four focused programs, the exact 2,352-byte original table comparison and make check pass. Main's judge reports 1,389 files and zero violations, preserving all inherited protections; inventory drift is reconciled.
* Actual Sonic callback still stops at missing editor input before animation consumption. Normal input still stops at Gamma motion, frame 1332, exit 1, with the identical previously inspected title image. No actor frame or N3b claim.
* sonic-animation-root-integration.json preserves the new checks. The last full gate and cold-source qualification remain daa443e4; next coherent gate follows the reached motion/lifecycle work.

### 2026-11-02 — Motion and particle lifecycle connected (integration review pending)

* Accepted Gamma motion c6b57032 and particle lifecycle 50fd7c33 are integrated, preserving source/judge commit separation. Gamma consumes the passed initialized player while its entry-time current-player alias remains null.
* Actual Main normal input reaches native_gamma_join_vertices at frame 1332, exit 1, with the identical outgoing-title image. No completed actor frame or N3b claim.
* Root's first arithmetic binding ran too early in Session construction and failed before scheduler initialization. Fix a2bcdd9f registers it in the live Gamma effects callback; repeated calls retain the same owner. The failed attempt remains recorded.
* Native app/force-load, six focused programs and make check pass. An added nonempty caller check uses that real arithmetic owner and stops at the unrecovered renderer; removing the binding is caught.
* Imported motion comparison retains 465 rows, zero value failures and two FP partials, strict exit 2. Particle comparison retains 1,109 cases, zero value failures and all 237 individual FP partials, strict exit 2. Unchanged broader preservation/holdouts/mutants remain reviewed packet evidence.
* Judge sealing preserves all inherited paths: 1,398 protections, zero drift. Headerless symbol proposals required a corrected registration of both rows; provenance now passes. Inventory is reconciled.
* motion-particle-integration.json retains exact checks, failures and scope limits. Particle rendering/spawning, Gamma release, vertex welding and later common-tail calls remain open. Root integration review precedes the next gate; last full gate/cold source remains daa443e4.

### 2026-11-02 — Motion and particle combined gate and cold build pass

* Full gate at e1946df8 exits 0: 324 native programs, 617 Python tests, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. Its seven skips remain reported.
* The first gate failed at a missing observation-output argument. Two unit rows now put all arguments in the second TSV field; generated commands pass. Failed log and correction receipt remain preserved; game code and comparisons were unchanged.
* A separate same-source run passes all six qualified offline raster checks. Only the inherited volume case-alias capability remains skipped across these checks.
* Fresh git-export native build and force-load closure pass without original executable/DLL or prebuilt game objects; only copied public SDL3/libusb is reused. The app reaches PJoinVertexes at frame 1332, exit 1, with identical outgoing-title image.
* motion-particle-gate.json, motion-particle-qualified-rasters.json and motion-particle-source-only.json retain exact scope. STATUS is regenerated from this real gate; no completed actor frame, N3b or gameplay claim follows.
* Weld worker 75ca9e77 was explicitly released for heavy execution after the gate, continuation 8db8effd. Next: actual welding and source-backed Sonic editor-state binding; preserve renderer/release and all inherited numeric limits.

### 2026-11-02 — Source-backed Sonic state binding admitted (focused qualification)

* Runtime fidelity cfa8fef1 accepts the signed editor-word and existing Metal-owner bindings. Root fixed the missing mission-owner provenance; recheck e1486737 accepts the exact native/reference counterpart guard and unchanged runtime tokens.
* Main source a06b2e40 and annotation da18a495 now let the real Sonic callback initialize its player, own animation table and request zero, then stop at sonic_model_graph. Its entry-time current-player alias remains captured null.
* Main app/force-load, five generated native test commands, 19 provenance tests, 17 judge tests and make check pass. The 5,201-case source comparison and all 81 caller pairs exactly match the reviewed observation hashes.
* Main has 1,404 protected paths with zero drift; no inherited protection was removed. The counterpart catalog preserves the reference fixture and rejects additional owners; warning debt remains open.
* Normal input still stops at Gamma welding at frame 1332, exit 1, with identical title image. Dynamic alternate-model behavior, models/common tails and N3b remain open; last full gate/cold source is e1946df8.
* sonic-editor-root-integration.json records this admission. Gamma's qualified weld initialization/restoration prefix is now awaiting independent review; active matrix-based welding remains explicit.

### 2026-11-02 — Gamma weld initialization/restoration prefix admitted

* Reviews 67687b4b/d5e68301 accept cdf05b41 within its declared prefix. Main source 993baed6 preserves passed-player/current-alias behavior, canonical geometry and arena-backed backup lifetimes. Active mode 1 still stops at CalcMMMatrix before table consumption.
* Actual Main normal input reaches native_gamma_update_laser_targets at frame 1332, exit 1, with identical outgoing-title image. No complete welding, actor frame or N3b claim.
* Native app/force-load, four generated caller/owner commands and make check pass. The 1,200-case original comparison has zero mismatches, including 248 failure prefixes. Original traversal of the real 589-object graph matches all five rows and mode publication.
* Source/judge separation is retained. Makefile and unit registrations were appended around the current Sonic additions and corrected argument rows. The evidenced helper symbol is registered; all 1,412 protections are present, with none removed.
* gamma-weld-root-integration.json records exact checks and limits. Accepted holdout/mutant evidence is reused; allocator correctness, exact fault PCs and arbitrary alias mutations remain unqualified. Last full gate/cold source remains e1946df8.
* Sonic model initialization continues independently. Next required Gamma work includes laser targets, model matrices and the remaining common tail, followed by an integrated actor-frame check.

### 2026-11-02 — Gamma input restoration reaches model matrices

* Reviews b0a1211e/91b4b5a8 accept the actual 4c3870 body: two ordered raw buffered-input copies, not laser targeting. Main source ebb6e313 borrows the existing E102WK allocation and Input normalized array.
* Main normal input reaches native_gamma_get_model_matrix at frame 1332, exit 1, with the unchanged title image. No matrix values, actor frame or N3b completion are supplied.
* Native app/force-load, four generated caller checks and make check pass. The 636-case source comparison has zero mismatches, including 469 failure prefixes. Seventeen judge tests pass.
* Only unchanged input-declaration consumer hashes and existing warning-header evidence were rebound. The original-caller proof script is explicitly protected; all 1,418 protections are retained with zero drift.
* gamma-input-root-integration.json preserves commands, identities and limits. The later history producer, matrices and actor work remain explicit; last full gate/cold source is e1946df8.
* Sonic model-prefix observer and callback-dependency corrections are committed separately in its candidate branch and awaiting fresh recheck.

### 2026-11-02 — Sonic model initialization prefix connected

* Source 0203bf72 and Root wiring d8dc82d2 consume the reviewed model prefix. Recheck 6444da27 closes actual-pair observation and callback-dependency findings; the corrected probe preserves its old ABI and all prior case observations.
* The shipping callback now reaches LoadCharTextures on the real normal/Metal initialization path. Changed normal siblings stop at PJoinVertexes. This is not model rendering or later Metal appearance.
* Main app/force-load, new callback/owner checks, adapted existing callers and make check pass. Each original 80-case cohort retains zero value failures and the same 34 individual FP partials, strict exit 2.
* Existing caller assertions remain: initialization sets Stand before the texture stop, and a repeated callback now reaches unbound controls. No fixture mode reset hides that transition. Failed former-boundary expectations remain recorded.
* The generated callback equals the shipping source; header dependencies and inline-loader prerequisites are complete. Only the unchanged sound-table consumer fingerprint was rebound. No inherited protection was removed.
* Normal input remains at Gamma GetMMMatrix, frame 1332, exit 1, with unchanged title image. sonic-model-root-integration.json records focused scope. Full gate/cold qualification remains e1946df8 until the next combined run succeeds.

### 2026-11-02 — Sonic model/input integration gate and cold build pass

* Full gate at e9bf38a8 exits 0: 330 native programs, 622 Python tests, reference R1–R4, three native menu/save journeys and sixteen startup comparisons. Seven skips remain reported.
* Six qualified offline raster checks pass separately with no skips; only the inherited volume case-alias capability remains skipped across those checks.
* Fresh source-export native build and force-load closure pass without original EXE/DLL or prebuilt game objects. Only copied public SDL3/libusb is reused. Normal input still reaches GetMMMatrix at frame 1332, exit 1, with the identical outgoing-title image.
* sonic-model-input-gate.json, sonic-model-input-qualified-rasters.json and sonic-model-input-source-only.json retain exact commands and limits. STATUS is regenerated from the real gate. No completed actor frame or N3b claim follows.
* Matrix worker 348117da was explicitly released after the gate (continuation 0a651d8d). It reports a private reference measurement at frame 1334: no earlier producer, zero initial count/buffer/scratch, invalid getter preserves destination. That candidate still requires final qualification/review; native timing remains 1332.
* Next work is measured matrix activation and the remaining Sonic initialization calls, retaining all inherited numeric partials and explicit later boundaries.

### 2026-11-02 — Measured matrix state and Gamma activation admitted

* Reviews a906aec7/1cf36a71 accept 57593398 and its exact shared patches. Main core 32e3a533 and activation 31b22599 use one persistent Session matrix owner and the existing Display arithmetic/rotation primitives.
* Original runtime proves zero initial count/limit/buffer/destinations/scratch and no prior producer. Getter order is 54, 30, 39, 2, 37; only node39 words 4–7 become negative zero. Reference/native timing stays 1334/1332.
* Main normal input reaches native_gamma_update_fan at frame 1332, exit 1, with unchanged title image. Active PJoin still stops before unqualified matrix argument selection/deformation/attachments. No actor frame or N3b claim.
* Native app/force-load, actual owner/getter/rotation fixture, imported/generated motion program and make check pass. All 1,223 core observations and 957 partial identities match the candidate; 774 imported rows retain zero value differences and three partials, strict exit 2.
* Matrix annotations and symbol widths consistently cover 64 bytes. Historical no-runtime-witness text is identified as an earlier checkpoint. Warning evidence is rebound without retiring debt; all 1,441 protections remain.
* model-matrices-root-integration.json retains focused proof. Last full gate/cold source remains e9bf38a8; next coherent qualification follows remaining initialization work.

### 2026-11-02 — Gamma fan native candidate reaches display

* Packet gamma-fan-native, base bdb61450, source c8967938 recovers the complete 178-byte fan body. It borrows the passed initialized Player and original E102WK arena words; the captured current-player alias stays null.
* Original first call at frame 1334 proves zero speed/fan input and returns phase 2048, height 0x3e47c5ac and zero tilt. Full extra words, matrix buffers/destinations, weld scratch and stack are retained; original inputs are unchanged.
* Private exact Root wiring advances normal input to native_gamma_display at frame 1332, exit 1, completed 1330. The inspected outgoing-title capture is unchanged; no completed actor frame or N3b claim.
* Development 909 and final holdout 4,493 cases have zero value mismatches, with 733 and 3,434 individual FP partials, strict exit 2. Seven compiled core and four compiled binding faults are caught.
* App/force-load, new real caller, eight inherited caller programs and static checks pass at -j2. Eleven unchanged judges retain numeric results and all emitted partial identities; imported matrices retain 774 rows and three partials.
* Root owns the minimal Display/source-list hunks, test registration, inventory and admission. All 1,441 protections remain, including 53 local absences; the finite proposal adds nine paths. No manifest refresh or full gate was run.
* PACKET.md and VERIFICATION.json retain source, owner, caller, commands and limits. Active PJoin arguments/deformation/attachments and display/controller bodies remain explicit boundaries; shared Session/PlayerSystem fields and later Gamma code are unchanged.

### 2026-11-02 — Gamma fan integration packet ready for Root

* In packet/gamma-fan-integration, source fadef4b7 and exact wiring eb8ae446 integrate accepted c8967938; candidate judges bdfb4359 are retained separately as 07028705. Reviews 9cd78257/e3b89d79 found no bounded-scope defects.
* Shipping app/force-load and nine native programs pass at -j2. Normal input with a private retained save copy reaches native_gamma_display at frame 1332, exit 1, completed 1330. The inspected outgoing-title hash remains c7d02f64. No actor frame or N3b claim.
* All 909 development cases and both streams match, including 733 complete FP partial identities, strict exit 2. Accepted 4,493-case holdout with 3,434 partial identities and eleven compiled faults are reused under unchanged contracts.
* Finite judge union retains all 1,441 protections and adds nine. Two registration hashes change; 53 absent ignored inputs remain protected. Local judge exit 1 reports only those absences. Generated inventory passes; authored dispositions and open debt stay unchanged.
* gamma-fan-integration.json and packet/gamma-fan-integration record commands, app state/image, source/judge hashes and limits. Main remains untouched; Root owns adoption and coherent gate. No full gate, cold proof, original runtime witness rerun or Sonic continuation is included.

### 2026-11-02 — Gamma fan integration adopted on Main

* Main fast-forwards to 08884f1d after Root confirms accepted fan source bytes and exact reviewed Display wiring. No algorithm changed during integration.
* Root judge check verifies all 1,450 local protected inputs with zero violations; inventory accounting and make check pass. An initial inventory invocation used the wrong directory; the correct tools/inventory command passes.
* The same admitted commit has nine passing native programs, shipping app/force-load closure and normal-input Display boundary at frame 1332, exit 1, with unchanged title image, qualified in the integration worktree. Main binaries have not been rebuilt this turn.
* All 909 development observations and 733 FP partial identities are preserved, strict exit 2. Last full gate/cold source remains e9bf38a8; no actor frame or N3b acceptance.
* Sonic integrator bfa7ff8a is explicitly released at max -j2; Gamma display worker 53a0367d retains the other build slot and sole Ghidra ownership.


### 2026-11-02 — Sonic initialization integrated on fixed matrix base

* Packet source fe617ecb consumes accepted e057f048 and exact shipping callback texture/scene borrowing; canonical captures, owners and matrix activation remain intact.
* App/force-load and thirteen generated programs pass at -j2. Source/helper 650/1,162 cases retain exact old prefixes plus one exhaustion case; both model 80-case reports retain all 34 FP partials each, strict exit 2.
* Three binding faults and two new failed-rollback/other-step negative faults are caught; 36 focused Python tests and static/profile checks pass. No full gate or cold export.
* Fixed-base normal input stops at Gamma Fan at frame 1332, completed 1330, exit 1, with inspected identical outgoing-title image. Newer Main ba88c5cc includes fan 08884f1d and its separate Display frontier; no combined run is claimed.
* The 1,460-path union retains all base, Sonic and fan protections. Local hash check has precisely 53 inherited binary and nine newer fan absences; no other drift. Root reconciles finite registration/hash/inventory changes and runs the coherent gate.
* reference/packets/sonic-initialization-integration contains exact commands, review lineage, admission recipe and limits. No actor frame, N3b or whole-app low-memory recovery is proved. Heavy slot clear.

### 2026-11-02 — Sonic initialization combined with Gamma fan

* Main source 0df5f4d1 uses accepted e057f048 algorithms and actual shipping texture/scene callback wiring from fe617ecb. Newer Gamma fan and Display owners remain byte-identical.
* Root app/force-load and five focused native programs pass. Fresh normal input reaches native_gamma_display at frame 1332, exit 1; inspected outgoing-title capture is unchanged.
* Sonic candidate retains 650/1,162 exact cases and both 80-case model reports with 34 individual FP partials each, strict exit 2. No fresh full controller replay is claimed.
* Root make check passes with all 1,460 protected files present and matching; source and judge commits remain separate. Final integration review, coherent gate and cold export remain pending.
* Gamma display worker has been asked to hold heavy execution after its current command; Root awaits explicit slot-clear acknowledgement before the full gate. No actor frame or N3b claim.

### 2026-11-02 — Sonic/fan integration full gate and cold source qualified

* Reviews b1df6ead and 6be50e40 accept the final combined integration at 709f2744 without findings.
* Full make -j10 gate exits 0: 333 native programs, 622 Python tests with seven reported skips, reference R1–R4, three native menu/save journeys and sixteen startup comparisons.
* Six omitted offline raster checks pass separately with no skips; only the inherited volume case-alias capability remains skipped. All numerical partial/failure limits remain explicit.
* Fresh git source archive contains no original EXE/DLL or prebuilt game objects. Copied public SDL/libusb only; native build and force-load closure pass at -j2. Normal input reaches Display at frame 1332, exit 1, with the identical inspected title image.
* sonic-initialization-fan-gate.json, sonic-initialization-fan-qualified-rasters.json and sonic-initialization-fan-source-only.json retain commands and limits. No actor frame, N3b, active welding or complete gameplay acceptance.
* Gamma display draft b5a3cea9 remains separate and unqualified; Root releases worker 53a0367d after this serialized qualification to finish source comparisons and real renderer composition.

### 2026-11-04 — Macintosh takeover and publication

* The user requested publishing Main and a complete Macintosh handover. DiveMac SADX jobs remain stopped; unrelated services remain running.
* docs/HANDOVER-MACINTOSH-20261104.md contains the takeover prompt, verified frontier, qualification limits, inputs, recovery paths and next display tasks. The adjacent recovery JSON maps all 46 offloaded directories and six archive manifests.
* Gamma display checkpoint is published separately at packet/gamma-display-native, head 1aa91341. The interrupted edit is preserved; retained logs reveal bounded development checks plus failed caller/asset-overlay attempts, not complete qualification.
* The private supplement under ~/.local/state/sadx-macintosh-handover-20261104 retains ignored dossiers/logs, project memory and canonical archive restore manifests. Game assets and compiled binaries remain outside Git.
* Qualified game source remains 709f2744: 333 native programs, 622 Python tests, cold-source Display1332/title; no actor frame or N3b. This documentation-only handover adds no new runtime qualification.

### 2026-11-04 — Advisor challenges and closes handover instruction gaps

* Independent advisor 2efe53fb accepts published checkpoint preservation with no P1, conditional on bootstrap corrections: executable Python/sa_tools setup, explicit duplicate fan exclusions and fresh reception/save paths.
* The handover now gives five destination reception gates, exact pins/package checks, six manifest verification, safe regular-file extraction, missing-protected-input staging and unique save-copy/run evidence.
* Root validates shell/Python command syntax, private extraction and all six manifests, three save-copy hashes, the existing pinned venv and all 1,460 protections. Fan commits 2ad7a4e9/1cb3885f are explicitly excluded; display history starts at 114a9db3.
* docs/handover-macintosh-20261104-review.json records findings, corrections and limits. No SADX runtime/build/service was restarted; actual Macintosh reception and baseline remain destination-side requirements.

### 2026-11-04 — Worker B private CharacterSelect checkpoint tooling

* N3b now has a private asset-tree builder, semantic/content checker and compiled draw-suppression runner on packet/cs-journey. Worker A owners are unchanged.
* Canonical and reconstructed-prefix hashes remain c414e173; appended pack remains 382e3e53. Fourteen fixture checks pass; the registered unit runner and existing Gamma display unit compile.
* Fresh app and compiled mutant runs exit 1 at Metal device unavailable before any state or image. Suppression qualification remains open, explicitly not counted as caught.
* Reused orchestrator Display1332 evidence passes semantic assertions and fails the drawn goal on the inspected outgoing title c7d02f64. No actor frame or N3b claim.
* make -j2 check exits 2 at protected-manifest validation: 27 inherited violations and two new unregistered test files. No manifest or gate tool changed; no full gate run.
* reference/packets/cs-journey/PACKET.md and VERIFICATION.json retain commands, asset proof, real exits and the required Metal runtime, aligned draw and fault reruns before promotion.

### 2026-11-04 — Gamma display draw packet remains incomplete

* Source 7ad3c08 shares recovered __DrawModel dispatch in object_draw. Existing object and actual Gamma constructor/display tests pass; no animated Gamma body is submitted.
* packet/draw-path preserves draw, traversal, sampler and callback evidence. The two callback slots differ; the angle sampler has an active loader hook.
* All 1,126 native topology observations match the retained original digest. New placement observations stop before frame/action selection. Five faults compile and change native output, without original-body qualification.
* Fresh original execution traps in Unicorn initialization after a denied hardware query. Fresh normal input exits 1 before its first frame because Metal is unavailable, with no screenshot.
* make -j2 check passes source checks and fails protected judge registration. No full gate, full oracles, source-only build, differential body holdout or fresh render-state oracle ran.
* reference/packets/gamma-display-draw/PACKET.md and VERIFICATION.json retain exact commands, digests, review correction and limits. The caller still stops at native_gamma_display_action_clip_no_scale; N3b remains open.
### 2026-11-04 — Gamma first animated body submitted

* packet/draw-path-2 source f814c96 completes the first ordinary body action through the shared renderer: 77 motion nodes, 98 draws and 2,862 vertices, then the explicit missing arm export 50 boundary.
* Recovered MDATA2 traversal and sampling, Gamma callback, numeric ZYX quirk and actually reached constant-material, normal and normal/UV primitive dependencies reuse canonical owners.
* Preserved topology 1,126 and placement 1,024 cases remain exact. New draw development 1,253 and holdout 4,325 cases have zero value failures; five requested compiled faults are caught.
* Numeric, callback, ordinary-tail, dispatcher and UV cohorts retain their reported FP partials. Normal-only primitives pass 1,536 development and 3,072 holdout cases strictly; nine extra renderer faults are caught.
* Nine affected units pass, including real constructor submission, generated reference and loop-guard cases. Suppressing the real model handoff fails the constructor vertex assertion.
* Fresh-save normal Metal run reaches frame 1332, completed 1330, exit 1 at arm export 50. Inspected image c7d02f64 remains the title because the stop precedes presentation; no completed actor frame or N3b claim.
* Source checks pass. make -j2 check exits 2 with 53 pending judge registrations; the separate profile check still reports the one unregistered loader angle hook, tested only while interpolation is disabled.
* reference/packets/gamma-display-draw-2/PACKET.md and VERIFICATION.json retain exact commands, counts, hashes, review and limits. Full gate, full suites, cold source-only build and Windows parity were not run.

### 2026-11-04 — Gamma arm and inactive display tail, still no presented frame

* packet/draw-path-3 implementation 987e176 imports export 50 with inverse proof and preserves the canonical and display prefixes. Private pack 2929e8a6 has 3,537 records; canonical assets are unchanged.
* The actual caller submits 106 draws and 3,060 vertices, including eight arm draws and 198 arm vertices. Both independent body and arm suppression abort its geometry assertion.
* Preserved topology 1,126 and placement 1,024 cases retain their digests. MDATA2 and new MDATA3 each match 1,253 development and 4,325 holdout observations; FP flags are not compared there.
* The arm and inactive tail match 1,024 development and 2,048 holdout values, with 680 and 1,364 FP partials. Preserved callback and ordinary-prefix partials remain; four new and five inherited faults are caught.
* Five focused native programs and 18 Python tests pass. Independent review corrected the typed laser owner, supplied matrix push and generated MDATA3 layout; keyed scale coverage detects the old count offset.
* Final normal input requests frame 1550 but exits 1 at frame 1332, completed 1330, in palette 0 D3DX stage-direction normalization. The inspected image remains title c7d02f64; no actor frame, signature distance or N3b claim.
* Source checks pass. make -j2 check exits 2 at 66 pending judge registrations; the range check retains one distinct unhandled angle hook across four reports. No full gate or source-only build ran.
* reference/packets/gamma-display-draw-3 retains exact commands, proofs, reviews, limits and the next normalization and common-tail boundaries. Masked-exception tail scope does not certify partial stores under unmasked faults.

### 2026-11-04 — Stage direction normalization reaches Gamma target-effects boundary

* packet/draw-path-4 source 6acd31d recovers D3DXVec3Normalize_SSE in the engine and borrows native Display SSE state through palette cleanup.
* Fresh PE/Ghidra evidence confirms threshold, unordered branch, arithmetic and destination-store order. Each cohort has 32,176 exact isolated Unicorn RSQRT fixtures; physical Intel estimates remain unverified.
* Whole-body development 4,096 and holdout 12,096 cases have zero value/control failures; 2,008 and 6,046 flag differences remain strict exit 2 partials. Three compiled faults are caught with 48, 621 and 3,740 value failures.
* The alias/unmasked-invalid native unit passes. Existing lighting receipt regression retains 1,597 exact values and 11 inherited flag partials. Independent review and fresh recheck found no blockers.
* Final normal input requests frame 1550 but exits 1 at frame 1332, completed 1330: source 0x48410d calls unrecovered GammaUpdateTargetEffects 0x4c4da0 after Display. No store or cleanup was skipped.
* Inspected screenshot remains the blue title c7d02f64. Drawn checker exits 1 at its outgoing-title guard, before signature distance; neither frame 1450 nor a CharacterSelect present is claimed.
* Source checks pass; make -j2 check exits 2 at 71 pending judge registrations. New range has zero unhandled profile intersections. Judge manifest and gate tools are unchanged; no full gate ran.
* reference/packets/gamma-display-draw-4/PACKET.md and VERIFICATION.json preserve commands, exits, proof and limits. Target/gun/held/ground/collision continuation and N3b remain open.

### 2026-11-04 — Macintosh reception and Gamma display admission

* Reception on Macintosh passes: published Main d2de538 and draft 1aa9134 verified, private supplement and six manifests checked, pinned tools and 1,460 protections verified, and Main's Display1332 baseline reproduced with the title hash.
* Two draft failures were diagnosed, not masked: playerwk+0x11c is the character center_height (Gamma14), and the private asset tree used symlinks that the sound-bank containment guard rejects. The canonical pack lacked the three standalone-imported display resources; they regenerate byte-identically.
* The display work is admitted without the two fan commits: topology, body, render leaves, arm export50, inactive tail and D3DX normalization. The caller submits 106 draws/3,060 vertices; normal input completes the display and stops at native_gamma_update_target_effects.
* Judges: 1,126 topology and 1,024 body cases, 1,253 animated-model and 1,222 transform cases, 1,024 tail/callback/ordinary cases, 4,096 normalization cases, all value-exact with explicit FP partials; compiled faults are caught. The appended pack is provenance-checked byte for byte.
* Full gate at ff5bb89 exits0: 340 native programs, 658 Python tests, R1-R4 and three native journeys. Independent review findings were fixed; one remaining limit is the presenter boundary.
* No actor frame is presented yet and the drawn CharacterSelect checker stays outside the gate. Next: complete the Gamma per-frame update so the frame presents, then enable the checker with its reference signature.

### 2026-11-04 — Gamma display admission review adjustments (no gate)

* Outcome: the journal no longer contains merge markers, and the fan caller pins the stop its fixture actually reaches.
* Changed: the complete display pack stops the fan fixture at native_gamma_draw_model_environment, because that fixture has no model environment. SetObjectDrawFunctions is labeled as the recovered selector for layouts 2 and 3. The reception record names gate source ff5bb89 and no longer points at a commit that is not on the branch.
* Verified: native-gamma-fan-test passes on game/imported and on the private display pack. animated_model.cpp compiles. Display values are unchanged; the unrecovered-layout failure name is the only engine change.
* Not run: full gate. The recorded admission gate remains ff5bb89.
* Next: implement the reached Gamma per-frame update tail, present the frame, then enable the drawn checker.

### 2026-11-09 — Linux portable lane at the Gamma target-effects stop (J, no gate)

* Outcome: Linux builds the portable core and native archives. Thirteen asset-free unit programs pass. The native game still stops at Gamma target effects. No actor frame is presented. No Mac worker is connected, so Metal, audio, controllers and 63 FPS are not certified.
* Changed: the Makefile and vendored arithmetic scripts select the host. A Darwin dry-run still uses xcrun, arm64 and macOS 14. Linux uses clang++ and flattens nested static archives. The SetObjectDrawFunctions annotation again sits on its declaration.
* Verified: `make -j4 portable` exit 0 and `make -j4 portable-units` exit 0. Isolated startup, library, input, sine, fog, screen, queue, view, sound, session, engine-table, input-mod constant and frame-control checks exit 0. Layers, provenance, readability, profile patches, owners and hygiene exit 0.
* Not run: full gate, oracles, native journeys and a source-only Mac build. `check_judge` exits 1. The Makefile hash changed, `9e279b4` already drifted `native_gamma_fan.mm`, and 53 case bins are absent. `sonic.exe` and imported assets are absent. `GammaUpdateTargetEffects` `0x4c4da0` remains a stub.
* Next: with the pinned executable on a Mac, recover `0x4c4da0`, then present one CharacterSelect frame. Commands are in `reference/packets/linux-host-20261109/MAC-VALIDATION.md`.

### 2026-11-09 — Gamma tail binds collision range and child dispatch (J, no gate)

* Outcome: the native Gamma binding calls the existing collision-range and child-dispatch owners. The live caller still stops at target effects, so no new frame is presented. No Mac worker is connected.
* Changed: `calculate_collision_range` stores `collision_component::calculate_range`. `run_children` calls `TaskScheduler::run_children` and reports a failed dispatch instead of the old unrecovered seam.
* Verified: `gamma-common-tail-binding` checks the 25 floor, the sphere range, two child updates, and a null-child failure. It is on `make portable-units`.
* Not run: full gate, oracles, native journeys and a source-only Mac build. `sonic.exe` is still absent, so `0x4c4da0` stays a stub. Metal, audio, controllers and 63 FPS remain uncertified.
* Next: recover `GammaUpdateTargetEffects` from the pinned executable, then present one CharacterSelect frame. Commands stay in `reference/packets/linux-host-20261109/MAC-VALIDATION.md`.

### 2026-11-09 — Mac gate is green at the same Gamma stop (J)

* Outcome: DiveMac reproduces the admitted stop and `make -j10 gate` exits 0. The native game still stops at `native_gamma_update_target_effects` on the private display pack. The picture is still the title. No actor frame is presented.
* Changed: the judge manifest records the host Makefile, the inherited fan fixture, and the common-tail binding test. Darwin compile flags stay xcrun, arm64, and macOS 14. No tolerance or expected value changed.
* Verified: gate exit 0, 341 native programs, 658 Python tests, R1–R4, and the three native menu journeys. Startup comparison exit 0, 16 checkpoints. The private-asset frontier exits 1 at frame 1332 with the title hash.
* Not run: the oracle suite. Stock `game/imported` still stops earlier at display object row 14 because that pack has no display objects. Ghidra kept no procedure at `0x4c4da0` after two imports. Independent review was not available.
* Next: recover `GammaUpdateTargetEffects` from the disassembly and the two callee dossiers, then rerun the private-asset frontier.

### 2026-11-09 — Gamma target effects, still on the title (J, no gate)

* Outcome: the private-asset frontier exits 1 at frame 1332 on the admitted save and now stops at `native_gamma_update_gun_effects`. The picture is still the title hash. No actor frame is presented.
* Changed: `gamma_target_effects::update` owns `GammaUpdateTargetEffects`. Mode 0 clears the scope, the lock timer and the distance, then the epilogue moves the scope from the task slot. Later modes keep the source order, including a cleared search id and the pressed reacquire.
* Verified: `gamma-target-effects` unit test exits 0. The Unicorn oracle exits 0, verdict pass, 83 cases, 6 of 6 mutants caught. The same-save frontier matches the admitted title hash, gamma pose, timer and save count.
* Not run: full gate, so `check_judge` and STATUS are not refreshed. The oracle suite was not run. Ghidra still has no procedure at `0x4c4da0`. Independent review was not available. Stock `game/imported` still stops at display object row 14.
* Next: recover `GammaUpdateGunEffects` at `0x4c44a0`, then present one CharacterSelect frame.

### 2026-11-09 — Gamma gun effects and the shadow blob seam (J, no gate)

* Outcome: the private-asset frontier exits 1 at frame 1332 and now stops at `native_gamma_shadow_draw`. The picture is still the title hash. No actor frame is presented. Stock `game/imported` is a different, earlier stop and is not this route.
* Changed: `gamma_gun_effects::update` owns `GammaUpdateGunEffects`. Mode 0 enters the idle frame, an empty lock list clears the marker, and the return clears the lock count. `gamma_shadow::update` owns `Shadow`: it asks for ground four units up, skips the blob when a logic tick was missed, and otherwise builds the flattened blob. The product has no land table, so the height is the image empty result. The blob itself stops at the unrecovered late draw.
* Verified: gun unit test and oracle exit 0, 76 cases, 6 of 6 mutants. Shadow unit test and oracle exit 0, 72 cases, 6 of 6 mutants. The display composition test, given an idle pad, now stops at `native_gamma_shadow_draw` with 106 draws. The same-save frontier keeps the title hash, gamma pose, timer 146167 and two saves.
* Not run: full gate, so `check_judge` and STATUS are not refreshed. The oracle suite was not run. Ghidra has no dossier for `0x4c44a0` or `0x49ee30`. Independent review was not available. The land walk and `late_DrawShadowObject` are outside the shadow oracle.
* Stock `game/imported` has no `display_objects` key, so Gamma display asks for row 14 and the map is empty. The admitted pack `2929e8a6` carries the eight rows from `tools/import/gamma_display_resources.py`. That append is the route. Rebuilding the stock import is not required to present the private-asset frame.
* Next: queue the shadow blob through the existing late-draw owner, then ground attributes, running effects, EntryColliList and underwater. A green gate and the additions-only judge refresh come after that checkpoint.

### 2026-11-09 — Shadow blob stops at the late model queue (gate exit 2)

* Outcome: the private-asset frontier still exits 1 at frame 1332. The stop is now `native_gamma_shadow_model_queue`. The picture is still the title hash. No actor frame is presented.
* Changed: the shadow binding pushes, translates, rotates and scales the live matrix stack. A null common-texture list does not select one. A missing queued texture list returns and the caller pops. This frame has already selected a ready list, so the blob stops where `lateDrawModel` would allocate its node.
* Verified: readability and provenance exit 0. The display composition test exits 0 with 106 draws and that stop. The same-save frontier keeps the title hash, gamma pose, timer 146167 and two saves. `make -j10 gate` on `52618b6c` exited 2. Provenance, readability and the unit tests that ran passed. `check_judge` was the failure: 14 inputs, the new gamma tests, probes, oracles and mutants, plus changed `manifest.tsv` and `native_gamma_display.mm`.
* Not run: the additions-only judge refresh. The gate was not green, and that refresh refuses the changed display test. STATUS was not regenerated. Journeys did not run. The oracle suite is separate from this gate. Independent review was not available. No Ghidra dossier for the gun or shadow entries.
* Stock `game/imported` still stops at display object row 14 because that pack has no `display_objects` key. The admitted pack `2929e8a6` has the eight rows. That remains a different route.
* Next: recover the late model node and the type-6 queue body, then the empty-land ground attributes, EntryColliList and underwater.

### 2026-11-09 — Oracle suite after the shadow-queue stop

* Outcome: `make -k -j8 oracles` exited 2, then `verdict.py` on the 257 reports exited 1. Counts: 147 pass, 99 partial, 11 fail, none missing.
* The gun, shadow and target-effects reports pass. `gamma_effects` is partial (559 FP partials, no value failures) and its exit 2 is why a plain `make oracles` stops.
* Fails, none of them this slice's Gamma files: colored polygon, crt asin/atan2/fabs/floor, d3dx perspective, floor angles, player reaction, sonic initialization helpers, sse math, x87 memory.
* Judge and STATUS remain unrefreshed. The gate on `52618b6c` is still exit 2.

### 2026-11-09 — Late model node and the collision entry list (J, no gate)

* Outcome: the Gamma display composition now stops at `native_gamma_underwater`. The shadow blob is a queued type-1 model node. No CharacterSelect frame is presented, because the frame still throws before consume.
* Changed: `late_draw_model` owns `lateDrawModel`. The native queue consumer draws a type-1 record and still stops on every other type. Empty land returns 0 from ground attributes. `collision_component::enter_list` owns `EntryColliList` and files the task on the existing list for its id.
* Verified: late-model oracle 48 cases, 6 of 6 mutants. Collision-entry oracle 48 cases, 6 of 6 mutants. Sprite-queue unit test still passes. Display test exits 0 with 106 draws, 3060 vertices, one queued model, and list 0 holding the task.
* Not run: the frontier, the full gate, and the oracle suite. STATUS is not refreshed. The shadow mesh is not drawn yet; consume would stop at `native_gamma_shadow_mesh`. Independent review was not available.
* Stock `game/imported` still stops at display object row 14 because that pack has no `display_objects` key. The admitted pack `2929e8a6` has the eight rows.
* Next: `RunUnderwaterStuff`, then a presented CharacterSelect frame. The changed display test needs the evidenced judge refresh before the gate can be green.

### 2026-11-09 — Green gate after the late model node (exit 0)

* Outcome: `make -j10 gate` exited 0. 345 native programs, 658 Python tests, R1–R4 pass, and the three native menu journeys pass. Startup comparison passed 16 checkpoints. No CharacterSelect frame is presented. The display composition still stops at `native_gamma_underwater`.
* Changed: the type-1 draw callback defaults so existing queue callers compile. The ten collision-list capacities are a reviewed numeric table. The save-warning review rebinds the title-scene header after a comment lost its addresses. The judge manifest records the late-model and collision inputs. Thresholds were not loosened.
* Verified: `build/gate-88e28e7e.log` ends `GATE_EXIT:0`. The record is `reference/production-integration-20261109/late-model-collision-gate.json`. STATUS was regenerated from that record.
* Not run: the oracle suite. The previous suite remains 147 pass, 99 partial, 11 fail. The eleventh fail is the `sonic_initialization-helpers` sidecar, which is not its own tracked slug. `gamma_effects` is still 559 FP partials and zero value failures. The two new oracles passed 48 cases before the gate and are now tracked. Independent review was not available. The frontier was not rerun.
* Stock `game/imported` still stops at display object row 14 because that pack has no `display_objects` key. The admitted pack `2929e8a6` has the eight rows.
* Next: `RunUnderwaterStuff`, including the position buffer at `0x43b960`, then draw the queued shadow mesh so a CharacterSelect frame can present.

### 2026-11-09 — Frontier on 8674f74b, recovery stopped for the merge

* Outcome: the normal-input frontier on this revision exits 1 at frame 1332, completed 1330. The stop is `native_gamma_underwater`. The screenshot is still the title hash `c7d02f642ae8e5493f19051e7cf13a06a2d1d103351e72b0576a108b52aba427`. No CharacterSelect frame is presented.
* Pose: gamma mode 1, id 2, player index 5, character 6, status 1, position `[400, 0, -20]`, rotation `[0, 16384, 0]`. Timer 146167, two saves, selected save 1, pending logic ticks 0, stage 0.
* Changed: nothing. `RunUnderwaterStuff` stays the named stub `native_gamma_underwater`. The shadow mesh is still not drawn. No new recovery was opened.
* Verified: isolated copy of the admitted saves, private pack `2929e8a6`, the character-select key schedule, `--exit-after 1550`. The process status was `FRONTIER_EXIT:1`. Log `build/frontier-8674f74b/stderr.log`.
* Not this slice: the oracle suite. It remains 147 pass, 99 partial, 11 fail. `gamma_effects` is still 559 FP partials and zero value failures. The 11 fails are colored polygon, crt asin/atan2/fabs/floor, d3dx perspective, floor angles, player reaction, sonic initialization helpers, sse math, and x87 memory. Independent review was not available.
* Stock `game/imported` still stops at display object row 14 because that pack has no `display_objects` key. The admitted pack has the eight rows.
* Next: `RunUnderwaterStuff` (`0x446f10`) on the bit-clear path, including the position buffer at `0x43b960`. The bit-set path stays a named failure until a frame reaches it. Then the type-1 shadow mesh, then a presented CharacterSelect frame.

### 2026-11-09 — Wrap-up gate after the oracle summaries (J, exit 0)

* Outcome: the rerun of `make -j10 gate` exited 0. 345 native programs, 658 Python tests, R1–R4 pass, and the three native menu journeys pass. Startup comparison passed 16 checkpoints. No CharacterSelect frame is presented.
* The first wrap-up run exited 2. `build/gate-8674f74b-wrap.log` failed only because `late_model_queue.json` and `collision_entry.json` were unmanifested. The rerun is `build/gate-8674f74b-reregister.log`, `GATE_EXIT:0`, recorded as `oracle-summary-gate.json`.
* Changed: the judge manifest hashes those two already-passing summaries. No product code changed. `RunUnderwaterStuff` stays the named stub `native_gamma_underwater`. The type-1 shadow mesh stays undrawn.
* Frontier, from the entry above: exit 1 at frame 1332, completed 1330, stop `native_gamma_underwater`, title hash `c7d02f642ae8e5493f19051e7cf13a06a2d1d103351e72b0576a108b52aba427`.
* Not run: the oracle suite. It remains 147 pass, 99 partial, 11 fail. Tracked census is 141 pass, 94 partial, 10 fail, 14 missing. The eleventh suite fail is the `sonic_initialization-helpers` sidecar. `gamma_effects` is still 559 FP partials and zero value failures. Independent review was not available.
* The 11 suite fails are colored polygon, crt asin, atan2, fabs, floor, d3dx perspective, floor angles, player reaction, sonic initialization helpers, sse math, and x87 memory.
* Stock `game/imported` still stops at display object row 14 because that pack has no `display_objects` key. The admitted pack `2929e8a6` has the eight rows.
* Next: `RunUnderwaterStuff` (`0x446f10`) on the bit-clear path, including the position buffer at `0x43b960`. The bit-set path stays a named failure until a frame reaches it. Then the type-1 shadow mesh, then a presented CharacterSelect frame.

### 2026-11-10 — RunUnderwaterStuff completes Gamma's tail (no gate)

* Outcome: the private-asset frontier still exits 1 at frame 1332, completed 1330, on the title hash. Gamma's common tail now completes, so the scheduler reaches Big and stops at native_big_player_controller. No CharacterSelect frame is presented.
* Changed: player_underwater::run owns RunUnderwaterStuff and record_position owns the pose recorder. Status bits clear, motion and player vectors zero, the no-control timer clamps, one pose per frame enters the history buffers, and the breath timer runs against the shadow top attributes and height. The breath countdown callback stays an explicit stub. PlayerSystem owns the history buffers.
* Verified: oracle pass, 117 development cases and a separate 64 case holdout seed, zero mismatches. Nine of nine mutants are caught. The unit test and the Gamma display composition pass; the composition now completes the tail with 106 draws and 3060 vertices. Independent review found no P1; its holdout and oracle blind spot fixes are included.
* Debt: recorded names for the pose recorder and breath callback in overrides. The underwater word still has its reference tier owner until the scene position consumer is migrated whole. The shadow fields have no writer yet, so the product reaches only the bit-clear path.
* Not run: the full gate and the full oracle suite. Source checks pass. The first Ghidra run rejected the stale snapshot profile; a fresh import is running and the capstone transcript is the retained evidence for this slice.
* Next: BigTheCat, then the remaining Miles, Knuckles and Amy controllers. The collision entry owner and the shadow model identity repairs come before the next accepted checkpoint.

### 2026-11-10 — Green gate after the underwater and collision owner slices (exit 0)

* Outcome: make -j10 gate exits 0 at 4c995847. The count is 346 native programs and 658 Python tests. Reference R1 to R4 and the three native menu journeys pass. Startup comparison passes 16 checkpoints.
* Changed: nothing in product code. The judge manifest registers the underwater oracle, probe, unit test and tracked summary. Two fingerprints rebind only: the collision capacity review after the EntryState repair, and the session header hash in the save warning review after the new session member.
* The first run of this gate exited 2 on that changed stub binding evidence. The rerun after the rebinds is green and recorded as underwater-collision-owner-gate.json.
* CharacterSelect is still not presented. The frontier stops at Big with the title hash. The shadow mesh is queued and not drawn.
* Next: the typed shadow model identity repair, then BigTheCat. Miles, Knuckles and Amy controllers remain stubs.

### 2026-11-10 — Typed shadow model identity and ground premise (no gate)

* Outcome: the frontier is unchanged. It exits 1 at frame 1332 and stops at native_big_player_controller on the title hash. The shadow mesh is queued and not drawn. No CharacterSelect frame is presented.
* Changed: the late model queue carries a typed model identity on the node. Shipping dispatch reads that identity and the typed texture list instead of the model word and its pointer floor; the layout word stays as provenance for the reference tier. The Gamma binding queues the imported object_shadow model and no longer contains its executable address. The queue texture list field has a semantic name. Shadow ground sampling fails explicitly when land candidates are loaded.
* Verified: late model queue oracle passes 48 cases and catches six of six mutants. The late model and sprite queue units pass, including new dispatch checks for a small native model id and for each missing owner. The Gamma display composition still completes at 106 draws and 3060 vertices. The private pack now imports object_shadow and its hash is 14b35914.
* Next: draw the queued shadow mesh through the model owner, then BigTheCat. The remaining review debt is the gun and shadow holdout audit, effect mode enums and the forwarding service simplification.

### 2026-11-10 — Shadow blob draws through the late queue (no gate)

* Outcome: the frontier is unchanged. It exits 1 at frame 1332 and stops at native_big_player_controller on the title hash. No CharacterSelect frame is presented, because Big still stops the exec phase before the frame consumes its queue.
* Changed: direct basic models now draw PositionNormalUv triangles through the recovered polybuff function. The Gamma shadow callback captures the model environment and the common texture list selected at queue time, re-selects that list at consumption, and draws the imported shadow blob model. The display composition loads regular group 0 like the product title flow, so the common list is real in the test.
* Verified: the display composition completes and then draws one shadow draw with six vertices through consume_draw_queue. The basic model oracle still matches on all 2427 cases with the same 172 FP flag partials; the new triangles target has its own event tag. Both dispatch swap mutants are caught. Source checks pass.
* Next: BigTheCat mode zero and its reached tail. Miles, Knuckles and Amy controllers remain stubs. The gun and shadow holdout audit remains open.

### 2026-11-10 — Big asset closure imported (no gate)

* Outcome: nothing new is visible. The frontier still exits 1 at frame 1332 and stops at native_big_player_controller on the title hash.
* Changed: the private pack append now folds BigAnimData and BigWeldInfo from their pinned initializers, imports the request-zero Stand action and the weld pair arrays, and records every other declaration with an explicit unavailable boundary. The session loads big-actor.json when present and binds the weld rows to the shared scene. The private pack hash is now 91914982.
* Verified: the Big assets unit checks all 90 declarations, 105 recipes, the constructed row 96 boundary, weld pairs and the Stand motion identity. The Gamma display composition still passes on the regenerated pack. Source checks pass.
* Next: the Big selection core and binding. Its physics callees and equipment tail remain explicit dependencies.

### 2026-11-10 — Big selection core reaches its action update (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Big now runs its entry prefix and stops at native_big_update_action_state, the first unrecovered callee inside BigTheCat. No CharacterSelect frame is presented.
* Changed: big_selection_core owns the entry, mode zero, stand mode and the common tail in source order. Shared physics and display callees are named seams; the session binding supplies the initialized player, animation table, weld table, collision and underwater owners. Other modes fail by name.
* Verified: the app builds, source checks pass, and the frontier stop moved from the whole-controller stub to the action update with semantic state still passing. No Big oracle yet; the Ghidra dossier for the action update is being imported after seeding its entry.
* Next: recover the reached idle path of BigUpdateActionState, then the mode-one physics bindings in the order they stop the frame.

### 2026-11-10 — Big runs mode zero and its tail to BigDisplay (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Big now runs its entry, action update entry, mode zero, set motion, equipment swaps, vertex weld initialize and rod update, then stops at native_big_display. No CharacterSelect frame is presented.
* Changed: the Big core covers the entry prefix, mode zero, the stand checker chain as named seams, and the common tail in source order. The binding supplies the initialized player, animation and weld tables, collision entry, underwater services pending, child tasks with their source callbacks as explicit stops, and the rod tip matrix work over the live collision centers.
* Verified: the app builds and the frontier stop moved in order through the action update, setup, set motion, equipment and weld boundaries. Source checks pass. No Big oracle yet; the checker dossiers are retained for the next recovery steps.
* Next: BigDisplay, then CharacterShadow. The stand checkers and mode-one physics bindings stop the following frames in that order.

### 2026-11-10 — Big reaches its display view check (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Big now runs through set motion, the equipment swaps, vertex weld initialize and the rod update, then stops at native_big_check_view inside BigDisplay. No CharacterSelect frame is presented.
* Changed: the action update entry and stand checker chain are recovered in the core with each checker as a named seam. Mode zero setup creates the direct-ahead child with its motion copy. The rod update writes both collision centers through the live matrix. BigDisplay starts in the core with its view check as the next seam.
* Verified: the app builds, source checks pass, and the frontier moved in order through the setup, set motion, equipment, weld and rod boundaries with semantic state still passing.
* Next: recover dsCheckViewV and the animated submit, then CharacterShadow. The stand checkers and mode-one physics bindings follow in stop order.

### 2026-11-10 — dsCheckViewV recovered and shared (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. BigDisplay now passes its view check on the reached tick and the tail stops at native_big_character_shadow. No CharacterSelect frame is presented.
* Changed: view_check owns dsCheckViewV with the exact pending-tick, depth and projected-bound comparisons, including the perspective reciprocal. The animated model clip check now delegates to it with the model center and clip-scaled radius instead of throwing for nonzero radius. Display supplies the live view facts and point transform.
* Verified: the view check oracle passes 116 development cases plus its separate holdout seed, five of five mutants are caught, and the unit checks pass. The Gamma display composition still passes. Source checks pass.
* Next: CharacterShadow, then the BigDisplay animated submit and the stand checkers in stop order.

### 2026-11-10 — MarathonRecomp review recorded (docs only)

* A delegated review of sonicnext-dev/marathonrecomp is recorded in docs/RESEARCH-marathonrecomp.md. Its static-recompilation product shape does not transfer (ADR-0005 to 0007 stand). The useful transfers are engineering discipline: a host-owned texture cache with upload-on-change (the Metal backend re-uploads per frame today), a transactional importer with a pack manifest and verify mode, and typed guest-layout headers. These are backlog packets behind N3b, not route work.
### 2026-11-10 — CharacterShadow recovered and bound in the Big tail (no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash, but the stop moved from native_big_character_shadow to native_big_shadow_draw. CharacterShadow now runs its empty-land path; no CharacterSelect frame is presented.
* Changed: character_shadow owns CharacterShadow with the water splash/ripple edge, prior-attribute rotation, the 200 radius land query, the complex-object distance cull and the shared polygon contacts in x87 value order. The Big binding supplies live shadowwk fields and stops by name at the unrecovered splash, ripple, distance, polygon, land-table and draw seams.
* Verified: oracle pass with 118 development cases and a separate 64 case holdout seed, zero mismatches; nine of nine mutants are caught; character-shadow, player-startup, player-initialization, gamma-shadow, view-check and player-underwater units pass; the Gamma display composition passes 106 draws and 3060 vertices. Provenance, readability, layer, owner and profile checks pass. The frontier ran with the main checkout private assets because this worktree has none.
* Limits: the effect, polygon, scalar and draw callees are fixture seams; the land walk is the next real recovery. Unicorn 2.1.4 misreports one NaN FCOMPP cull, so that branch is held by the unit test.
* Next: recover DrawCharacterShadow and the land walk, then the BigDisplay animated submit and the stand checkers.

### 2026-11-16 — DrawCharacterShadow bound in the Big tail (no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64, but the stop moved from native_big_shadow_draw to native_big_underwater_binding. The empty land table leaves the bottom at its default, so the source visibility gate skips the blob on this frame.
* Changed: native_big_binding owns DrawCharacterShadow. The service gates on pending ticks and the ordered depth comparison, computes the scale in x87 order, selects the common texture list, pushes and composes the matrix in source Z/X/Y order, queues the common shadow blob through the late model queue, and pops. BigActorAssets has no shadow object of its own, so the binding borrows the imported object_shadow from GammaActorAssets.
* Verified: make -j10 build/sadx-native exits 0. Provenance, readability and layer checks exit 0. character-shadow, gamma-shadow and view-check units exit 0. The checker ran against the main checkout private assets with this worktree's binary. The retained dossier is draw-character-shadow-49f0b0.disasm.txt.
* Limits: the draw is not observed on this frame because the unrecovered land walk leaves bottom_y at the source default. No oracle covers DrawCharacterShadow; the retained assembly is the evidence.
* Next: the Big underwater binding, then the land walk that produces a real shadow contact.

### 2026-11-16 — shared underwater product services (no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64, but the stop moved from native_big_underwater_binding to native_amy_player_controller. No CharacterSelect frame is presented.
* Changed: native_underwater_binding owns the RunUnderwaterStuff product services (player pose, convert-to-global and breath seams) and the PlayerView assembly once. Both bindings keep their own motion identity and physics boundaries; Gamma reports the same stops in the same order.
* Verified: make -j10 build/sadx-native exits 0. player-underwater passes 117 development and 64 holdout cases with zero mismatches; the player-underwater and native-gamma-display units exit 0 (106 draws, 3060 vertices). Provenance, readability and layer checks exit 0.
* Limits: Big now runs the recovered underwater product without a stop on this frame. The land walk still leaves the shadow bottom at the source default. The frontier checker's semantic state still fails at scheduled task 3/0 flags differ, as before.
* Next: the native Amy player controller, then the land walk that produces a real shadow contact.

### 2026-11-10 — Big stand checker analysis recorded (docs only)

* A delegated analysis of the seven Big stand and damage checkers is recorded in docs/RESEARCH-big-stand-checkers.md. Five return zero on the CharacterSelect preview path by source-proven guards. BigCheckFall transitions to MD_BIG_FALL because no grounded bit is set, and BigCheckNextAction is live because the preview sets input 12. The next Big recovery after the remaining controllers is the fall mode and the checker chain in that order.

### 2026-11-10 — Amy setup runs; Miles packet integrated next (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Amy mode zero now runs through its direct-ahead setup and stops at native_amy_initialize_auxiliary_a. No CharacterSelect frame is presented.
* Changed: AmySetupForPlayer creates its child with the copied motion words and clears the player work-word bit in source order.
* Verified: the app builds and the frontier stop moved with semantic state still passing.

### 2026-11-10 — Amy auxiliary initializers run (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Amy mode zero now stops at native_amy_initialize_auxiliary_d. No CharacterSelect frame is presented.
* Changed: the first three Amy mode-zero auxiliaries run with their source gates. The event task requires the current character and global mode to match, one word is cleared, and the stage-event table scan finds no CharacterSelect entry. usPlayer has a bootstrap owner.
* Verified: the app builds and the frontier stop moved with semantic state still passing.
* Next: the remaining Amy auxiliaries in stop order, then Knuckles. The Miles kRows table needs its constexpr review entry at the next gate.

### 2026-11-16 — Knuckles asset closure and selection controller (no gate)

* Outcome: Knuckles has an imported request-0 action and weld closure, a selection core and binding. The private app loads it when knuckles-actor.json is present; the frontier still stops inside Amy.
* Changed: InitKnucklesAnimData folds 115 PL_ACTION rows from 90 declarations and InitKnucklesWeldInfo its 30 join rows; recipe 36's constructor is statically proved. The core recovers the entry prefix, modes zero and one and the common tail; unrecovered callees stay named seams.
* Verified: build/sadx-native exits 0. The unit test loads 90 declarations, 115 recipes and 30 weld rows, then drives exec_selection_knuckles to native_knuckles_idle_state.
* Verified: player-underwater, character-shadow, gamma-shadow, view-check, native-gamma-display and the Big/Amy/Miles asset units exit 0 against the main private assets.
* Verified: the frontier boundary stays at native_amy_initialize_auxiliary_d, frame 1332, title hash c7d02f64 with semantic state passing, against both private asset trees.
* Not run: full gate. Provenance reports the two pre-existing usPlayer overlaps from the base commit; readability, layers and profile patches are 0. KnucklesDestruct 0x472180 has no Ghidra procedure and stays an explicit stop.
* Next: the Knuckles idle-state and action-update seams in stop order.

### 2026-11-10 — Amy completes its first frame (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Amy now runs mode zero and the full common tail; the stop is native_knuckles_idle_state. No CharacterSelect frame is presented.
* Changed: Amy setup creates its direct-ahead child with the copied motion words and clears the player work-word bit. The three stage auxiliaries run behind their character, global-mode and stage-word gates. The post-shadow collision adjustments and the final cleared word run in source order.
* Verified: the app builds and the frontier stop moved through the setup, auxiliaries, display, post-shadow and finish boundaries with semantic state still passing.
* Next: Knuckles idle state, then Miles in traversal order. Frame two work follows once every actor finishes frame one.

### 2026-11-10 — Knuckles auxiliary setup runs (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Knuckles mode zero now stops at the next seam after its auxiliary setup. No CharacterSelect frame is presented.
* Changed: the auxiliary task is created with its copied motion words and player index, mirroring the Amy and Big setups.
* Verified: the app builds and the frontier stop moved with semantic state still passing.

### 2026-11-10 — Knuckles collision shape runs (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. It now stops after the Knuckles collision shape update. No CharacterSelect frame is presented.
* Changed: the shape update enables the collision records and rewrites the first damage byte outside the glide animation range. The glide rewrite stays an explicit seam.
* Verified: the app builds and the frontier stop moved with semantic state still passing.

### 2026-11-24 — Knuckles reference point and death-zone index recovered (no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64, but the stop moved from native_knuckles_reference_position to native_miles_action_update. No CharacterSelect frame is presented.
* Changed: Knuckles_PositionReference wraps x and z through the source 100-unit period, measures the reference displacement, and writes the seven level words from the three source tables. The reference point and levels share one typed State owner. IsInDeathZone_ indexes the 43-stage character-mask table and returns zero on a null entry; a matching character reports the unrecovered object intersection.
* Verified: make -j10 build/sadx-native exits 0. The native-knuckles-assets test still stops at native_knuckles_parameters; player-underwater, character-shadow and view-check units exit 0; provenance, readability, layers and constexpr tables are 0. The checker ran against the main checkout private assets with this worktree's binary: frame 1332, title c7d02f64, semantic state passed, stop native_miles_action_update. The retained dossier is knuckles-position-reference-death-zone.disasm.txt, and the far branch matched a Unicorn execution of the original instruction stream bit for bit.
* Limits: the CharacterSelect path is game mode 12, so the source death-zone gate never calls IsInDeathZone_ here; its non-null object intersection and other stages remain untested. The level writer has no differential oracle, only the retained emulator comparison.
* Next: native Miles action update, then the next named stop in the character-select frame.

### 2026-11-24 — Miles action update prefix recovered (no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64, but the stop moved from native_miles_action_update to native_miles_auxiliary_a. No CharacterSelect frame is presented.
* Changed: Tails_Act1's entry now runs the Chao-stage branch, the damage gate and MD_MILES_STND's five-checker chain, stage pickup/action pair, GetAnalog gate and contact/speed slide gate in source order. The Chao setup, next-action, jump, hurt-reaction and ring seams stay missing; fall, grab, attack and damage take their source zero branches, and the stage pair and slide gate use their source guards and arithmetic.
* Names: MilesCheckNextAction, MilesCheckFall, MilesCheckJump, MilesCheckGrab, MilesCheckAttack, MilesCheckDamage, MilesHurtReaction and MilesChaoSetup are recorded in overrides.tsv from the raw assembly.
* Verified: make -j10 build/sadx-native exits 0. The native-miles-assets test stops at native_miles_parameters because its probe has no Gamma parameters; player-underwater, character-shadow and view-check units exit 0; provenance, readability, layers and profile patches are 0. The checker ran against the main checkout private assets with this worktree's binary: frame 1332, title c7d02f64, semantic state passed, boundary stop native_miles_auxiliary_a.
* Limits: only the entry and stand prefix are recovered; the other mode bodies and the GetAnalog composition remain explicit seams. The probe's parameter stop precedes the app's auxiliary stop.
* Next: the Miles auxiliary setup, then the next named stop in the character-select frame.

### 2026-11-10 — Miles auxiliaries and collision center run (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Miles mode zero now stops at native_miles_collision_range after its display view check. No CharacterSelect frame is presented.
* Changed: both Miles auxiliaries create their elemental children with copied motion words. The collision center is the converted center-height offset plus the task position in the first record.
* Verified: the app builds and the frontier stop moved with semantic state still passing.

### 2026-11-10 — Every preview actor completes frame one (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Every preview actor now finishes its first frame; the stop is sonic_common_model_slot_20 on the following Sonic tick. No CharacterSelect frame is presented.
* Changed: the Miles collision shape writes its record enables, damage byte and mode centers. SET_COLLI_RANGE stores the speed length plus player height on the collision work.
* Verified: the app builds and the frontier stop moved with semantic state still passing.

### 2026-11-10 — Sonic common model slots imported (no gate)

* Outcome: the frontier still exits 1 at frame 1332 on the title hash. Every actor finishes frame one; Sonic now stops on the next tick at sonic_join_vertices_CalcMMMatrix. No CharacterSelect frame is presented.
* Changed: the Sonic importer declarations now include common-tail object slots 3, 14, 15, 19, 20, 58, 60, 62 and 63 after the initial action, preserving the exact Sonic prefix bytes and Stand identity. The Sonic binding resolves declared slots and keeps undeclared ones explicit.
* Verified: the canonical and private packs regenerate with the original prefix digest, the app builds, and the frontier stop moved with semantic state still passing.

### 2026-11-27 — SonicDisplay recovered (J, no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on title hash c7d02f64 with semantic state passing, but the stop moved from sonic_display to sonic_character_shadow. No CharacterSelect frame is presented.
* Changed: SonicDisplay now runs the shared view check, saves and restores the z, constant-attribute, control and material state, sets the SuperSonic or Sonic palette, selects the Sonic texture list, splices slot six's weld row when the live sibling changes, runs the non-stretch MorphStretchyFeet branch, builds the collision-center body frame and either draws the table action through the animated model owner or the generated action through its allocation. Event model, light-dash, stretchy-feet animation and paused shadow remain named seams.
* Names: Sonic_MorphStretchyFeet 0x493500, Sonic_DrawOtherShit 0x494400 and Sonic_DrawShit 0x494570 are recorded in overrides.tsv from the mod loader pointers and the display call sites.
* Asm correction: the stored Ghidra pseudocode omits the post-texture body at 0x4949f2..0x494b38; capstone shows the morph, matrix and body calls, and the recovered function follows the assembly.
* Verified: make -j10 build/sadx-native exits 0. sonic-model-native, sonic-initialization-native, sonic-animation-integration, native-editor-binding, view-check, character-shadow and native-gamma-display exit 0. The checker reports frame 1332, title c7d02f64, semantic state passed and stop sonic_character_shadow. Provenance, readability, layers, profile patches, global owners and constexpr reviews are 0.
* Limits: the body draw uses the imported table record; the generated-action branch is not reached in the preview. The foot-model restore is a proven same-value no-op because the private pack does not declare source slots 16 and 21 and imports no stretch variant.
* Next: native CharacterShadow on the Sonic common tail, then the collision list and underwater steps.
### 2026-11-27 — BigDisplay submit recovered and wired (no gate)

* Outcome: BigDisplay now draws. The CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64 with the stop at sonic_display. The new unit drives Big's exec path through the imported Stand action and records 55 draws and 2947 vertices.
* Changed: big_selection_core owns the recovered display body. It checks the shared view, sets depth, palette and constant attributes, selects the BIG texture list, translates by collision record 0, applies the source Z/X/Y rotation and scale, and draws the event, edit or imported action branch before restoring state. The paused shadow call stays inside the display as the source has it.
* Changed: native_big_binding supplies the render, texture, action and event leaves. The source ds_ActionClip path computes a scale, but this build stores zero in CallbackModelScale, so the canonical no-scale owner is used.
* Verified: make -j10 build/sadx-native exits 0. native-big-display, native-big-assets, view-check, character-shadow, native-gamma-display and native-render-state exit 0. The boundary run passes with exit 1, frame 1332, stop sonic_display and title hash c7d02f64.
* Verified: provenance, readability, layers, constexpr tables and profile patches are 0.
* Limits: the edit-mode static draw and DrawEventModel branches are named seams. No Big oracle exists; the unit is the evidence. The CharacterSelect frame is not presented because Sonic stops first.
* Next: recover SonicDisplay, then the Big stand checkers and the land walk.
### 2026-11-27 — Miles display submit recovered (no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64, stop sonic_display, semantic state passed. Miles is not reached until Sonic passes. The real Miles scheduled callback now reaches its display submit in the native-miles-assets unit: 34 draws and 3519 vertices before the named tails seam.
* Changed: MilesDisplay 0x460c40 runs the view check, palette 2, status gates, imported MILES texture list, body placement and collision center, then submits the imported Stand table action through ds_ActionClipNoScale. The TitleScene display callback now invokes it instead of throwing native_miles_display.
* Names: SADXFunctionsNew.h declares MilesDisplay at 0x460C40; the classic header calls the same entry Tails_Display. The Ghidra body stops at 0x460cc0 because the 0x403070 texture wrapper tail-jumps, so the middle came from a retained capstone stream.
* Verified: make -j10 build/sadx-native exits 0. native-miles-assets, view-check, character-shadow, player-underwater and native-gamma-display pass. Provenance, readability, layers and profile patches exit 0.
* Limits: no oracle covers MilesDisplay; the retained disassembly and evidence note are the record. Event models, generated actions, the timer override, MILES_OBJECTS rows 14/15 and the 0x45d9d0 fade tail stay named seams.
* Next: the tails/fade tail with rows 14/15, then the Miles auxiliary callbacks in stop order.
### 2026-11-27 — KnucklesDisplay body submit recovered (no gate)

* Outcome: the CharacterSelect Knuckles display now checks the view, sets z compare, runs the display counter, selects the KNUCKLES texture list, places the body, submits the imported Stand action and, for the guarded slide and ice animations, the two trailing frames, restores the render state and submits the paused shadow. The private unit reports 35 plus 35 body draw commands.
* Changed: the harness runs the real exec and task display callbacks; the display body and the shared DrawCharacterShadow tail are named game-tier steps, and the action submit reuses the canonical animated model and imported Knuckles motion resources.
* Seams: the dig normal offset, the KILL and CART orientations, the generated mtnmode-2 action and DrawEventModel stay named explicit stops. The source Stand action tree carries equipment rows 58..65 only; rows 66..73 are the separate hand chain and are outside this action in the original.
* Asm corrections: the ordinary orientation uses 0x8000 minus yaw while the placement carry negates yaw, and the trailing wrap count comes from the requested action while the drawn action uses the effective word.
* Verified: make -j10 build/sadx-native exits 0; native-knuckles-assets, view-check, character-shadow, player-underwater and native-gamma-display exit 0; provenance, readability, layers, profile patches and constexpr tables exit 0.
* Verified: make native-character-select-display stays at frame 1332, stop sonic_display, title c7d02f64 and semantic state passed.
* Not run: full gate. The changed unit body is a judge input and the manifest was not refreshed under the no-judge-edit constraint; check_judge also reports missing ignored corpora in this worktree.
* Next: the next named CharacterSelect display seam, then the KILL, CART, dig and generated display branches in source order.
### 2026-11-29 — Sonic CharacterShadow tail recovered (J, no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64 with semantic state passing, but the stop moved from sonic_character_shadow to sonic_direct_ahead_exec. No CharacterSelect frame is presented.
* Changed: the Sonic common tail now runs CharacterShadow through the shared owner, then clears the collision hit state or enters the collision list and stores the source range, then runs the shared RunUnderwaterStuff owner. DrawCharacterShadow is shared by the shadow service and the paused display branch.
* Fields: playerwk +0x1dc is the embedded shadowwk, +0x126 is the current action word and +0x38 is the speed vector. The empty land table is explicit; loaded land and the polygon, splash and ripple callees stay named seams.
* Asm correction: capstone over the pinned executable shows the tail compares the current action word against the super-stand action and one unidentified word, and the task mode against the six ice modes, before the collision step. The earlier named seam covered only the shift and the shadow.
* Verified: make -j10 build/sadx-native exits 0. sonic-model-native, sonic-initialization-native, sonic-animation-integration, native-editor-binding, character-shadow, player-underwater and view-check exit 0.
* Verified: oracle-character-shadow 118 cases and oracle-player-underwater 117 cases both pass unchanged. Provenance, readability, layers and profile patches are 0.
* Verified: the boundary run passes with exit 1, frame 1332, stop sonic_direct_ahead_exec and title hash c7d02f64.
* Next: the SonicDirectAhead collision task execution at 0x493c70.

### 2026-11-29 — Miles display tails interpolation (J, no gate)

* Outcome: the Miles display now runs the source tails interpolation over the imported MILES_OBJECTS rows 14/15 and submits the two extra tail-action draws. The native unit reports 102 draws and 10557 vertices, three times the earlier 34/3519, and stops at the fade seam native_miles_display_tail.
* Changed: append_miles imports the interpolation object rows after the tail models, and the updated actor metadata exposes them. MilesDisplay now applies the source offset, clamps its interpolation word, adjusts both object angles for two draws with the constant-attribute bit set, restores them and pins their Z angle.
* Verified: `make -j10 build/sadx-native` exits 0. native-miles-assets, native-big-assets, native-amy-assets, native-gamma-display and native-big-display exit 0 against the regenerated private pack (pack sha256 53e6b51a, canonical prefix c414e173 unchanged).
* Verified: the frontier stays at exit 1, frame 1332, stop sonic_character_shadow, title c7d02f64 with semantic state passing. Provenance, readability, layers, profile patches and constexpr tables exit 0.
* Limits: the fade-driven object rows 16/17 are not imported, so that branch and the 0x45d9d0 fade tail stay named seams. No oracle covers MilesDisplay; the asset unit observes the draws.
* Next: the Miles fade tail and its MILES_MODELS morph rows, then the remaining display branches in source order.
### 2026-11-29 — SonicDirectAhead collision task recovered (J, no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64 with semantic state passing, but the stop moved from sonic_direct_ahead_exec to sonic_direct_ahead_action_model. No CharacterSelect frame is presented.
* Changed: SonicDirectAhead now selects its mode from the live player task and event byte, saves the three sensor rotations and limits on the first tick, sets its restore destructor, runs the aim-relative angle updates, and defers deletion for an absent player. The 136-byte work is typed; the binding supplies the player, object and scheduler owners.
* Asm corrections: the preview does have a player task, so the reached path is the first-tick setup, not the null-player deletion; every path then copies the first sensor's yaw and pitch into SONIC_OBJECTS slot 55.
* Seams: the camera and event branches (modes 2 and 3) and the player-zero slot 55 write stay named. Slot 55 is an aura node outside the frozen imported pack, so the write reports sonic_direct_ahead_action_model.
* Verified: make -j10 build/sadx-native exits 0. sonic-model-native, sonic-initialization-native, sonic-animation-integration and native-editor-binding exit 0; sonic_initialization_native still stops at its parent-task seam.
* Verified: the boundary run passes with exit 1, frame 1332, title c7d02f64, semantic state passed and stop sonic_direct_ahead_action_model.
* Verified: provenance, readability, layers, profile patches and global owners are 0.
* Next: import or explicitly own SONIC_OBJECTS slot 55, then the next scheduled Sonic children in stop order.

### 2026-11-29 — Sonic aura transform slot imported and the direct-ahead write wired (J, no gate)

* Outcome: the private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64 with semantic state passing, but the stop moved from sonic_direct_ahead_action_model to native_player_auxiliary_initializer. No CharacterSelect frame is presented.
* Changed: the Sonic actor import appends SONIC_OBJECTS slot 55, the aura transform tree, after every existing declaration, so the first 2949 selection records, the initial Stand action and its digest stay byte identical. The tree adds 158 records: 62 objects, 19 models and their vectors, meshes, indices and one shared material array.
* Changed: SonicDirectAhead's final stores now copy the first sensor's yaw and pitch words unchanged into the imported slot 55 rotation for player zero. The angle words are 32-bit copies, with no truncation; the source reads the sensor and writes the aura on every path.
* Asm correction: the source model renderer never tests nbMat. It masks each meshset material id and indexes the material list directly, so a source model can declare zero materials while its meshes still name the shared list. The importer now imports the entries the meshes index and the pack decoder bounds those ids by the imported list length.
* Verified: make -j10 build/sadx-native exits 0. sonic-model-native, sonic-initialization-native (new aura-copy assertion), sonic-animation-integration, native-editor-binding, selection-pack-append, selection-character-pack, native-character-selection-assets and the Gamma/Big/Amy/Miles/Knuckles asset and display units exit 0 against the regenerated packs.
* Verified: the frontier boundary run passes with exit 1, frame 1332, title c7d02f64, semantic state passed and stop native_player_auxiliary_initializer. Provenance, readability, layers, profile patches and constexpr tables report no problems.
* Packs: canonical 3486 records and 778420 bytes, digest 56d2018d; the private append pack is 961090 bytes, digest 7c996e3c. The previously pinned 2949-record prefix digest 58541b2d is unchanged.
* Judge inputs touched for the root's fix(judge): test_sonic_actor_resources (3302/760168 to 3460/772476), gamma test appended ids (3303 to 3461), gamma probe old count (3302 to 3460), selection pack counts and Stand (3328/766112/3303 to 3486/778420/3461), CharacterSelect DTO count (3328 to 3486), constexpr review evidence hash for character_pack.
* Next: the CharBubble player auxiliary initializer now stops the frame, then the Sonic effect and jiggle callbacks in stop order.

### 2026-11-29 — Display batch gate green (I+J)

* Outcome: every scheduled preview actor now draws through its recovered display body in unit proof: Gamma 106 draws, Big 55, Miles 102 with tails, Knuckles 35 and 35, Amy and Sonic through their table actions. The connected frontier still exits 1 at frame 1332 on the title image, stop native_player_auxiliary_initializer, so no CharacterSelect frame is presented yet.
* Changed: Sonic, Big, Miles and Knuckles displays recovered; Miles tails interpolation with rows 14 and 15; Sonic shadow, collision list and range, underwater, DirectAhead and the slot 55 aura import composed in source order.
* Debt removed: DrawCharacterShadow is one shared owner for all six actors (about 425 lines removed). The Makefile display append now depends on every actor import module.
* Judge: fix(judge) registers the batch test and pack count changes with evidence at reference/production-integration-20261110/display-batch-judge-evidence.json. The fresh Sonic model oracle is partial with values matching and 34 FP partials, identical to the tracked baseline.
* Gate: make -j10 gate exit 0, 353 native programs, 658 Python tests, recorded at reference/production-integration-20261110/display-batch-gate.json. The first run failed only on save-warning stub evidence in the refactor inventory; that fingerprint was rebound after proving the stubs unchanged.
* Next: the CharBubble player auxiliary initializer, then Sonic initialization effect and jiggle children, toward the first presented CharacterSelect frame.

### 2026-11-29 — Sonic initialization effect and jiggle children recovered (J/S, no gate)

* Outcome: the two Sonic initialization children now execute recovered bodies through the scheduler; the connected frontier is unchanged at exit 1, frame 1332, stop native_player_auxiliary_initializer, title hash c7d02f64, semantic state passing. No CharacterSelect frame is presented.
* Changed: SonicInitializationEffect allocates the 32-byte work, copies SONIC_OBJECTS slots 45, 46 and 47 and SONIC_MOTIONS slot 0, then installs the shared executor seam and the recovered destructor. Sonic_Jiggle_Main switches on the action byte, runs the vertical-speed clamp, spring damping, phase advance and the three rotation words, and Sonic_Jiggle_Delete restores the quill model. The camera swing and the three vertex-deformation passes are named seams.
* Fields: the jiggle motion work is 64 zeroed bytes, read at +0x08, +0x0c, +0x28, +0x2c and +0x30; the effect work is 32 zeroed bytes, read at +0x0c, +0x10, +0x14, +0x18 and +0x1c. Both layouts have static offset proofs.
* Asm correction: CreateElementalTask image 2 allocates only the task work and image 3 allocates task plus motion work, so the effect allocates its own 32-byte block. 0x440560 is not Sonic-specific; every character initialization effect installs it.
* Verified: the new oracle matches 694 development and 200 holdout cases with zero value mismatches; it is partial only because the native x87 model records the precision flag (887 flag differences).
* Verified: 7 of 7 mutants caught. make -j10 build/sadx-native exits 0. sonic-initialization-native (new bodies), sonic-model-native, sonic-animation-integration and native-editor-binding exit 0.
* Verified: provenance, readability, layers, profile patches, global owners, constexpr tables and repository hygiene report no problems.
* Not run: full gate. New judge inputs need root registration: tools/oracles/verify_original_sonic_jiggle.py, tests/probes/native_sonic_jiggle_probe.cpp, tests/fixtures/sonic_jiggle_mutants.json and the changed tests/unit/sonic_initialization_native.mm. The private-asset frontier used copied ignored inputs.
* Next: the camera-relative swing callees, the three vertex-deformation passes and the shared executor 0x440560, then the CharBubble packet.
### 2026-11-29 — CharBubble auxiliary task (J, no gate)

* Outcome: the CharacterSelect frontier still exits 1 at frame 1332 on the title hash c7d02f64 with semantic state passing, but the stop moved from native_player_auxiliary_initializer to native_miles_auxiliary_b_task. No CharacterSelect frame is presented.
* Changed: the shared PInitialize auxiliary task now runs player/char_bubble init, stores the display, exec and destructor callbacks, selects the source character group (Sonic 2, Tails 0, Big 1, Knuckles 3, Amy 4; Gamma none) and keeps typed state, variant, wait, list and index work. The exec's state, variant, animation-frame trigger, water gate, blend display and empty-list delete are recovered; the node chain update, sprite draw and cleanup remain named stops.
* Asm: ObjectSelectedDebug 0x4f88a0 is a bare zero return, so the editor branch is dead. The spawn body 0x4a04c0 returns before allocating unless bit 1 of the player's shadow top attributes is set; the selection preview has it clear. The row +0x34 roll thresholds are 0.1 for variant 0 and 0.4 for the only rolling variant, 2.
* Verified: make -j10 build/sadx-native exits 0. char-bubble, player-startup, player-initialization and player-underwater units exit 0. oracle-player-startup exits 0 with 167 cases and 77 flag partials per profile, unchanged; oracle-player-auxiliary-effect stays partial with 43 cases and 5 flag partials; oracle-crt-rand reports 41,718 calls and zero mismatched words.
* Verified: the boundary run passes with exit 1, frame 1332, stop native_miles_auxiliary_b_task, title hash c7d02f64 and semantic state passed. Provenance, readability, layers, profile patches and global owners report no problems.
* Limits: the exec itself is not reached in the frontier run because the list-1 Amy direct-ahead stub stops the frame first; the char-bubble unit covers the reachable first-tick path. The Miles a/b and Knuckles auxiliary stubs are the next stops in source order.
* Next: the Miles auxiliary a/b tasks, then the Knuckles auxiliary task, to let the list-2 CharBubble exec reach its chain-update stop.

### 2026-11-29 — Sonic initialization effect slots and shared executor (J, no gate)

* Outcome: the Sonic initialization effect's object and motion identities are imported and its shared executor now runs in unit proof; the connected CharacterSelect frontier still exits 1 at frame 1332 on the title hash, stop native_player_auxiliary_initializer. No CharacterSelect frame is presented.
* Changed: SONIC_OBJECTS slots 45/46/47 and SONIC_MOTIONS[0] append after every existing Sonic declaration, so the 2949-record prefix digest 58541b2d, the Sonic Stand action and the slot 55 identity stay unchanged. The canonical pack is 3560 records and 938320 bytes, digest 4f418b21.
* Changed: the selection pack gains MorphTracks and MorphKeys records for the NJS_MKEY_P shape keys; CharacterPack validates the shape motion graph and the Sonic loader types the four effect identities.
* Changed: CharacterInitializationEffectExecutor 0x440560 and its destructor 0x440540 move into the shared player/character_initialization_effect owner, typed from PL_FACE. Modes zero to four store playerwk pfp, swap the sibling/original/morphed object links, advance a FACETBL row or an eventwk.face frame, and free when the player is absent.
* Asm correction: the executor issues no draw call; the scene display draws the linked object. The event face update 0x418860, the character face table row and the face morph walk 0x4404d0 with BigMorphVertices 0x4385b0 are named seams.
* Verified: make -j10 build/sadx-native exits 0. sonic-initialization-native drives absent-player free, mode zero and one idle, the table frame advance and the event face mode. sonic-model-native, sonic-animation-integration, native-editor-binding, selection-pack-append, selection-character-pack, native-character-selection-assets and the Gamma, Big, Amy, Miles and Knuckles asset and display units exit 0.
* Verified: test_sonic_actor_resources has nine tests, test_gamma_actor_resources fourteen, test_private_native_assets eighteen and test_selection_actions_import ten, all passing. oracle-sonic-jiggle is the unchanged partial with values matching and 887 flag mismatches.
* Verified: provenance, readability, layers, profile patches, constexpr tables and global owners exit 0. The frontier result is exit 1, frame 1332, stop native_player_auxiliary_initializer, title c7d02f64, semantic state passed.
* Packs: canonical 3560 records, 938320 bytes, digest 4f418b21; display append 4423 records, 1120990 bytes, digest fdd8a800; private pack 1120990 bytes with the same canonical prefix.
* Limits: the connected preview does not reach the effect; the event face, table row and morph seams remain. No gate was run and nothing was pushed.
* Next: recover the event face update and the face morph blend, then the CharBubble auxiliary initializer that stops the connected frame.
### 2026-11-29 — Knuckles auxiliary direct-ahead child recovered (J, no gate)

* Outcome: the Knuckles auxiliary child now runs its recovered direct-ahead body, but the private-asset CharacterSelect frontier is unchanged at exit 1, frame 1332, stop native_miles_auxiliary_b_task, title hash c7d02f64 with semantic state passing. No CharacterSelect frame is presented.
* Identity: Knuckles_AuxiliaryTask 0x477d30 pushes callback 0x475260 and copies KNUCKLES_OBJECTS rows 51, 53 and 52 from the 0x7c9480 setter. 0x475260 has SonicDirectAhead's mode dispatch, 0x88-byte work, sensor limits and 0x7b3820 restore destructor; it is the direct-ahead family, not the emerald radar (0x476660/0x477d90 and the 0x4a31d0 radar task).
* Changed: KnucklesDirectAhead selects its mode from the live player and event byte, saves and restores the three sensor rotations, initializes the sensor limits and adjusts the aim-relative angles; the initializer installs the typed 0x88 work. The importer exposes the three object identities, which were already in the pack, so the private pack digest stays 7c996e3c.
* Verified: make -j10 build/sadx-native exits 0. native-knuckles-assets reports 90 declarations, 115 recipes and 35 + 35 body commands; player-underwater, character-shadow and view-check exit 0.
* Verified: the boundary run exits 1 at frame 1332, stop native_miles_auxiliary_b_task, title hash c7d02f64 and semantic state passed. Provenance, readability, layers and profile patches exit 0.
* Verified: a temporary probe ran the created child twice: the first tick saved the three sensor rotations and set the restore destructor; the second tick stopped at native_knuckles_direct_ahead_event_flag because the unit fixture has no event work.
* Limits: camera and event modes 2 and 3 stay explicit. The mode 1 sensor adjustment is composition evidence from the byte-identical SonicDirectAhead body. The radar/piece task is separate.
* Judge inputs: reference/constexpr-table-review.json needs new source evidence for src/player/knuckles_selection_core.cpp and src/runtime/native_knuckles_binding.cpp; reference/symbols/overrides.tsv, tools/import/knuckles_actor_resources.py and the Knuckles asset struct/loader changed. constexpr tables exits 1 only on those stale evidence hashes.
* Next: the Miles auxiliary a and b tasks, then the Knuckles auxiliary reaches mode 1 in the connected run.
### 2026-11-29 — Amy and Big direct-ahead children recovered (J, no gate)

* Outcome: both direct-ahead child tasks now execute recovered bodies. The private-asset CharacterSelect frontier still exits 1 at frame 1332 on title hash c7d02f64 with semantic state passing and stop native_miles_auxiliary_b_task. With the Miles and Knuckles auxiliary stubs bypassed for diagnosis, the frame advances past both direct-ahead tasks to sonic_jiggle_quill_model.
* Changed: Amy's setup copies AMY_OBJECTS rows 26, 28 and 27 and clears bit 1 of the first sensor's evaluation flags; Big's setup copies BIG_OBJECTS rows 22, 23 and 24. Both execs select mode from the live player and event byte, save the sensor triples on the first tick, run the aim-relative AdjustAngle updates, defer deletion for an absent player, and restore on destruction. Big's position tail applies its two fixed planes to objects 1 and 2.
* Asm corrections: the setup source's three copied words are object identities from the static model table, not parent motion words. Amy has no action-model store; Sonic's slot 55 write is unique. Big's objects 1 and 2 are position-controlled, so mode 0 saves and the destructor restores their positions while object 0 keeps its angles.
* Verified: make -j10 build/sadx-native exits 0. native-amy-assets, native-big-assets, native-big-display (55 draws, 2947 vertices), player-underwater and character-shadow exit 0. Provenance, readability, layers, profile patches and constexpr tables exit 0.
* Packs: private pack 4349 records, 961090 bytes, digest 7c996e3c; canonical prefix 3486 records, 778420 bytes, digest 56d2018d unchanged. The three sensor objects were already imported, so no record was added.
* Judge inputs touched: tests/unit/native_amy_assets.mm, tests/unit/native_big_assets.mm, reference/constexpr-table-review.json (Amy binding evidence hash and line), reference/symbols/overrides.tsv (AmyDirectAhead, RestoreBigDirectAheadAngles, LinePlaneParallel, BigDirectAheadPositions), tools/import/amy_actor_resources.py, tools/import/big_actor_resources.py, native-sources.txt (projection owner plus player_path and crt_floor dependencies).
* Limits: camera and event branches stay named seams; no oracle covers the direct-ahead bodies. The frontier still stops earlier at Miles auxiliary b, so the advanced stop is diagnostic only.
* Next: recover the Miles auxiliary a/b tasks and the Knuckles auxiliary task, then the Sonic jiggle quill-model seam.
### 2026-11-29 — Miles auxiliary a/b children recovered (J/S, no gate)

* Outcome: the CharacterSelect frontier still exits 1 at frame 1332 on title hash c7d02f64 with semantic state passing, but the stop moved from native_miles_auxiliary_b_task to native_knuckles_auxiliary_task. No CharacterSelect frame is presented; both Miles children now run.
* Changed: MilesInitializeAuxiliaryA/B create the flags-2 level-2 sensor and tail children; mode zero saves the root rotation and two segment positions and installs MilesRestoreAuxiliaryObjects. Mode one steps the sensor yaw/pitch limits or the vertical-speed tail pitch and places the two segments through MilesAuxiliaryTailUpdate (unit push, rotations, normalize, line/plane intersection, unit reset, pop).
* Asm correction: the shared setup copied the parent motion speed words to work +0x58. The source really copies three MILES_OBJECTS pointers (rows 6/9/8 for A and 7/10/11 for B) from the two 0x3c49d7x statics; the typed work now holds those imported identities. All six rows were already in the combined pack, so no new asset closure was imported.
* Fields: the sensor work is the source 0x88 block with limits at +0x28..+0x54 and saved rotation/positions at +0x64..+0x84; the tail work reads +0x10..+0x24. Both layouts have source-operand comments in the header.
* Verified: make -j10 build/sadx-native exits 0. Miles display is still 102 draws and 10557 vertices; player-underwater, view-check and character-shadow exit 0.
* Verified: boundary run passes with exit 1, frame 1332, stop native_knuckles_auxiliary_task, title hash c7d02f64, semantic state passed. Provenance, readability, layers, profile patches, constexpr tables, global owners, address dispatch and repository hygiene report no problems.
* Judge inputs: none new. The angle helpers reuse the already-oracled SonicDirectAhead primitives and the tail update is service composition over engine matrix/normalize/line-plane owners, so unit plus frontier is the required level.
* Limits: camera and event modes two and three stay named seams; the line/plane arithmetic is native float over the source expression order, not a new x87 oracle. No full gate; the private-asset frontier used copied ignored inputs.
* Next: the Knuckles auxiliary task, then the list-2 CharBubble exec.

### 2026-11-29 — Sonic jiggle quill model pair (J/S, no gate)

* Outcome: Sonic_Jiggle_Main's row 49 model swap is real: the jiggle child sets SONIC_MODELS[9] and its destructor restores SONIC_MODELS[8]. The connected private-asset CharacterSelect frontier is unchanged at exit 1, frame 1332, stop native_miles_child_b, title hash c7d02f64, semantic state passing; the frame does not reach the jiggle child, so no CharacterSelect frame is presented.
* Identity: SONIC_OBJECTS row 49 is the same NJS_OBJECT as slot 46. Its imported model is SONIC_MODELS[8]; the epilogue writes SONIC_MODELS[9] and Sonic_Jiggle_Delete restores [8]. The two models are separate exports, not the object row.
* Changed: the Sonic importer appends model 9's eleven-record closure after every existing Sonic declaration and exposes quill_object and quill_models; the 2949-record prefix digest 58541b2d is unchanged. SonicModelAssets owns the typed swap and JiggleServices calls it instead of a missing seam.
* Packs: Sonic selection graph 3545 records / 947128 bytes / cbb6c208; canonical Sonic plus Gamma 3571 / 953072 / 67144379; private display append 5a2a5cb6.
* Verified: make -j10 build/sadx-native exits 0. sonic-initialization-native, sonic-model-native, sonic-animation-integration and native-editor-binding exit 0; selection-pack-append, selection-character-pack, native-character-selection-assets and the Gamma/Big/Amy/Miles/Knuckles asset units exit 0; the Sonic/Gamma/private-asset and selection-import Python tests pass.
* Verified: oracle-sonic-jiggle is the unchanged partial with values matching and 887 flag mismatches. Provenance, readability, layers, profile patches, constexpr tables and global owners exit 0 after a Miles address-comment cleanup.
* Limits: the connected frontier stops at the unrelated Miles child b, so the real jiggle tick is not reached; the camera swing, the three model-9 vertex-deformation passes and their matrix/rand callees remain named seams. No full gate and no push.
* Judge inputs: tools/import/sonic_actor_resources.py, tools/import/gamma_actor_resources.py, tools/testing/private_native_assets.py, tests/python/test_sonic_actor_resources.py, tests/python/test_gamma_actor_resources.py, src/apps/native_character_selection_assets.hpp, src/apps/native_sonic_model_assets.hpp, src/runtime/sonic_model_assets.hpp, src/runtime/sonic_model_assets.cpp, src/runtime/native_sonic_binding.cpp, src/player/miles_selection_core.hpp, tests/unit/selection_character_pack.cpp, tests/unit/native_character_selection_assets.mm, tests/unit/selection_pack_append.mm, tests/unit/sonic_model_native.mm; pack old to new: Sonic 3534/932376/5ffdae5e to 3545/947128/cbb6c208, canonical 3560/938320/4f418b21 to 3571/953072/67144379, private 7c996e3c to 5a2a5cb6.
* Next: the Miles child a/b bodies, then the camera-relative swing and the three model-9 vertex passes.
### 2026-11-29 — Miles display fade tail and fade-driven rows (J/S, no gate)

* Outcome: MilesDisplay now runs the fade-driven rows 16/17 loop and the 0x45d9d0 fade-tail control. The private-asset unit reports 102 draws and 10557 vertices for both the idle path (stop native_miles_morph_tail_vertices) and the timer-gated fade path (stop native_miles_display_fade), where the fade path drew only 34 before.
* Changed: append_miles imports MILES_MODELS rows 7..13 and MILES_OBJECTS rows 12/13/16/17 after the existing Miles rows; the canonical prefix digest 4f418b21 is unchanged. display_tails selects the fade pair and offset, gates the animation advance behind the 0x25 request; display adds the paused/fade/pinned guards, the epilogue pop and material/control restore, and the 0x45d9d0 tail with the post-fade angle ramp.
* Verified: make -j10 build/sadx-native exits 0. native-miles-assets, native-gamma-display, native-big-display, native-amy-assets and native-knuckles-assets exit 0 on the regenerated private pack (pack sha256 369367f9, canonical 4f418b21). Suppressing the fade-driven submit drops the fade path from 102/10557 to 34/3519 with the stop unchanged.
* Verified: readability, layers, profile patches and constexpr tables exit 0; provenance reports only the inherited 0x3b22dc0 two-byte owner overlap and the worktree's missing ignored counterpart evidence, with no Miles errors.
* Not run: full gate and the frontier run. The 0x45ad40 morph, 0x4389d0 meshset refresh, 0x4390f0 normals, shared MorphPoints 0x439f20 and 0x45ac40 fade draw are unrecovered shared engine seams, so the integrated fade tail stops at the first morph and the post-fade ramp is source-complete but not reached at runtime.
* Judge inputs: tools/import/miles_actor_resources.py, src/runtime/miles_actor_assets.hpp, src/apps/native_miles_actor_assets.hpp, src/player/miles_selection_core.hpp, src/runtime/native_miles_binding.cpp, reference/constexpr-table-review.json, reference/miles-display-460c40.md and tests/unit/native_miles_assets.mm. Pack: 4490 records (private display append), canonical prefix 3560 records.
* Next: recover the shared MorphPoints 0x439f20/0x4387b0 and CalculateVertexNormals 0x4390f0, then 0x45ad40, so the fade tail and post-fade ramp run end to end.
### 2026-11-29 — Amy and Big mode-zero children recovered (J/S, no gate)

* Outcome: AmyChildTaskA/B/C and BigChildTaskA/B plus BigHud_Main now run recovered first-tick bodies. The connected frontier stays at exit 1, frame 1332, stop sonic_jiggle_quill_model, title hash c7d02f64 and semantic state passing; no actor frame is presented.
* Identity: Amy creates 0x4867c0 flags 2 level 3, 0x485c50 flags 3 level 3 and 0x485f40 flags 3 level 3 in AmyRose mode zero; Big creates 0x48c6a0 flags 2 level 3, 0x48c720 flags 3 level 3 and 0x470090 flags 2 level 6 in BigTheCat mode zero.
* Child A on both characters is the shared CharacterInitializationEffect installer: AMY_OBJECTS 30/31/32 and AMY_MOTIONS 0, or BIG_OBJECTS 26/27/28 and BIG_MOTIONS 0, then the shared executor and destructor.
* Amy B/C share the source model-swap body: parent-present check, requested PL_ACTION object equals AMY_OBJECTS 0, mode zero writes AMY_MODELS 2/4 into AMY_OBJECTS 4/5 and installs the paired destructor. Big B swaps BIG_MODELS 1 into BIG_OBJECTS 27 while the player task exists and restores BIG_MODELS 0.
* BigHud_Main installs BigHud_DrawWeightAndLife as its display on mode zero. The trail bodies, the HUD draw body and the shared event-face update stay named seams.
* Import: append-only effect, root and swap object/model rows and the shape motions; canonical prefix 4f418b21 with 3560 records and 938320 bytes unchanged; private pack 4699 records, 1333374 bytes, digest d5c8637f.
* Verified: make -j10 build/sadx-native exits 0; native-amy-assets, native-big-assets, native-big-display (55 draws, 2947 vertices), player-underwater and character-shadow exit 0, and the asset units drive every exec through its mode-zero body and next named seam.
* Verified: provenance, readability, layers, profile patches, constexpr tables, global owners and repository hygiene report no problems.
* Not run: full gate, oracles and m1; the new bodies are composition over imported identities and no pure core changed.
* Judge inputs: both native asset units, reference/symbols/overrides.tsv, reference/constexpr-table-review.json, both actor importers, character_actions.py and the actor asset structs/loaders.
* Next: the shared event-face update, then the Amy/Big trail and HUD draw bodies; the frontier still stops earlier at the Sonic jiggle quill model.

### 2026-11-29 — Miles initialization effect and jiggle children recovered (J/S, no gate)

* Outcome: the two Miles mode-zero children now execute recovered bodies. The private-asset CharacterSelect frontier stops at native_knuckles_heat_attack instead of native_miles_child_b, still exit 1 at frame 1332 with the title hash c7d02f64 and semantic state passing. No CharacterSelect frame is presented.
* Identity: 0x45e470 is MilesInitializationEffect, not a row-70 action setup: it allocates 32 bytes, stores MILES_OBJECTS row 70 and MILES_MOTIONS[0], then installs 0x440540 and 0x45bb80. 0x45bb80 selects MILES_OBJECTS 66/67 or 68/69 from taskwk flag bit 5 and EV_CheckCansel, then runs the shared CharacterInitializationEffectExecutor. 0x45b840 is the mod loader's Tails_Jiggle_Main; 0x45b810 is Tails_Jiggle_Delete.
* Changed: the jiggle compares only |spd.y| below twice the player speed, overwrites it with that magnitude capped at 4, maps the dead zone under 0.2 to zero and damps otherwise by 0.99, accumulates the njCos phase by clamp(ftol(|spd.y|*512)+0x800, .., 0xc00) and writes ftol(((spd.y*0.2)*cos)*4096) into taskwk.ang.z. Mode zero installs the delete and points objects 4/5 at model 4; the delete restores models 2/3.
* Assets: MILES_OBJECTS 66..70, MILES_MOTIONS[0] and models 2/3/4 append after every existing Miles record; the 2949-record Sonic prefix and the canonical 3571-record pack stay byte identical. The face shape importer now accepts a zero-key MDATA2 part, which the source morph walk skips.
* Verified: make -j10 build/sadx-native exits 0. native-miles-assets reports 102 draws and 10557 vertices; player-underwater, character-shadow and view-check exit 0.
* Verified: oracle-miles-jiggle matches 572 development and 200 holdout cases with zero value mismatches; it is partial only on x87 precision flags (766). All 8 mutants are caught.
* Verified: the frontier boundary run exits 0 at frame 1332, stop native_knuckles_heat_attack, title c7d02f64, semantic state passed. Provenance, readability, layers, profile patches and global owners report no problems; repository hygiene is clean.
* Limits: the inline tail vertex deformation after 0x45b9df is a named seam (native_miles_jiggle_deformation), so mode one stops there; the child-task-kind default stays unreachable. The face morph, face table and event-face callees remain shared seams.
* Judge inputs: reference/constexpr-table-review.json needs refreshed evidence hashes for src/player/miles_selection_core.cpp and src/runtime/native_miles_binding.cpp (constexpr tables exits 1 only on those five stale entries); new oracle inputs tools/oracles/verify_original_miles_jiggle.py, tests/probes/native_miles_jiggle_probe.cpp and tests/fixtures/miles_jiggle_mutants.json; tests/python/test_gamma_actor_resources.py and tests/unit/native_miles_assets.mm changed.
* Next: the Knuckles heat-attack child, then the shared face executor seams and the jiggle vertex deformation.

### 2026-11-29 — Knuckles heat attack and initialization-effect children (J/S, no gate)

* Outcome: the Knuckles heat-attack child and its first setup child now run recovered bodies. The private-asset CharacterSelect frontier is unchanged at exit 1, frame 1332, stop native_miles_child_b, title hash c7d02f64 and semantic state passing; no CharacterSelect frame is presented.
* Identity: InitKnucklesMaximumHeatAttack 0x474070 is the flags-2 level-3 first tick created by KnucklesTheEchidna; it installs KnucklesMaximumHeatAttack_Main 0x473fe0 as exec and the 0x51f680 nullsub as destructor, leaving display null. The exec reads the playerwk+0x86 idle timer pointer stored by the parent, increments taskwk+3, spawns particles on every fourth charging tick and draws the aura at the 120 clamp.
* Guards: the exec has only the live-playertwp destroy guard. The equipment, held-attack and Stand/Walk/Stop guards live in the already recovered Knuckles_IdleState, which leaves the timer at 0xffff in the no-input preview; the source-proven preview is idle, not a guessed no-op.
* Changed: Knuckles_ChildTaskA 0x475660 now binds KNUCKLES_OBJECTS rows 54..56 and KNUCKLES_MOTIONS[0] into the shared CharacterInitializationEffect executor; the importer appends the two-factor shape motion after every existing record, and the effect objects were already present.
* Packs: canonical 3571 records / 953072 bytes / 67144379 unchanged; knuckles prefix 4017 / 1035096 / f3cb62ac; private display append 4504 / 1314870 / 64142e87.
* Verified: make -j10 build/sadx-native exits 0. native-knuckles-assets keeps 35 + 35 body commands with the effect rows bound; player-underwater, character-shadow and view-check exit 0; new knuckles-heat-attack and knuckles-initialization-effect units exit 0.
* Verified: the boundary run exits 1 at frame 1332, stop native_miles_child_b, title hash c7d02f64, semantic state passed. Provenance, readability, layers, profile patches, constexpr tables and global owners exit 0.
* Limits: MaximumHeatAttack_ParticlesDisplay 0x4c1110 and the 0x4c1330 aura renderer stay named seams; the shared event-face update 0x418860 and morph 0x4404d0 stay seams. The diagnostic path next stops at the unrecovered ChildTaskB 0x473ce0 (not a Ghidra procedure), then the radar lineage 0x476440/0x475a70/0x475d50.
* Judge inputs: tools/import/knuckles_actor_resources.py, src/runtime/knuckles_actor_assets.hpp, src/apps/native_knuckles_actor_assets.hpp, src/player/knuckles_selection_core.{hpp,cpp}, src/runtime/native_knuckles_binding.cpp, tests/unit/native_knuckles_assets.mm, tests/unit/knuckles_heat_attack.cpp, tests/unit/knuckles_initialization_effect.cpp, tests/unit/manifest.tsv, reference/symbols/overrides.tsv, reference/constexpr-table-review.json; private pack 5a2a5cb6 to 64142e87.
* Next: recover Knuckles_ChildTaskB 0x473ce0, then the event-face update and the two heat-effect renderers.

### 2026-11-30 — Knuckles_ChildTaskB jiggle child (J/S, no gate)

* Outcome: Knuckles_ChildTaskB 0x473ce0 now runs its recovered body. The private-asset CharacterSelect frontier moves from the exec stop native_knuckles_child_b to the display stop native_gamma_display_arm_matrix_owner, still exit 1 at frame 1332 with title hash c7d02f64 and semantic state passing; no CharacterSelect frame is presented.
* Identity: the symbol database names 0x473ce0 but Ghidra has no body, so the extent is the next symbol 0x473fe0 and the create site in KnucklesTheEchidna mode 0 (0x47a8d7 pushes flags 3 and level 3). The 0x7c94b0 initializer binds KNUCKLES_MODELS 6, 4 and 5, so the body is the same jiggle shape as Tails_Jiggle_Main: it compares the requested action root with KNUCKLES_OBJECTS rows 0 and 1, clamps a damped speed spring with a 5.0 cap and 0.98 damping, and copies the chosen model's vertices through three Z rotations into model 6 while swapping object rows 49 and 50 onto it.
* Changed: the child is typed work mirroring the 64-byte motion block (spd.y at +0x08, ang_spd.z at +0x30). Mode zero installs KnucklesChildTaskBDestruct, mode one deforms and stores the angle in ang.z, and any other mode destroys the task and republishes the copy. The importer appends KNUCKLES_OBJECTS rows 0, 1, 49 and 50 plus KNUCKLES_MODELS 4, 5 and 6; the canonical prefix 3571 records, 953072 bytes and digest 67144379 is unchanged.
* Prerequisite: the recovered Amy and Big child services stored the transient per-callback Context, so the first frame past Knuckles child B crashed in amy_selection::AmyChildCalls. They now borrow the session player and scene owners; no behaviour changed.
* Verified: make -j10 build/sadx-native exits 0. native-knuckles-assets proves the child-b model swap and vertex copy; knuckles-heat-attack, knuckles-initialization-effect, knuckles-child-b, player-underwater, character-shadow, native-amy-assets, native-big-assets and native-big-display exit 0.
* Verified: check provenance, readability, layers, profile patches and constexpr tables exit 0. The capstone transcript is reference/production-integration-20261110/dossiers/knuckles-child-b.disasm.txt and the overrides rows carry evidence id knuckles-child-b-capstone.
* Limits: the display phase stops at the pre-existing Gamma arm-matrix seam before the next exec tick, so the shared event-face update is behind it and the ChildTaskA deformation is not reached. No oracle compares the new vertex copy; the point math is native float in source order.
* Next: the Gamma display arm matrix owner, then the shared event-face update.

### 2026-11-30 — Gamma display borrows the session model matrices (J/S, no gate)

* Outcome: the connected CharacterSelect run now completes Gamma's display phase. The frontier moves from the display stop native_gamma_display_arm_matrix_owner at frame 1332 to the exec stop native_gamma_update_laser_mode at frame 1333, exit 1, semantic state passing. No CharacterSelect frame is presented.
* The outgoing framebuffer is the title/menu image one frame later, sha256 e1a19967629fc3b437cb4bf491c2f21e16ee125c3a19290f2c158afcf9771d71, reference distance 86.7 > 12, so the drawn goal stays false.
* Changed: TitleScene::display_selection_gamma now borrows scene.session_.model_matrices_, the same State exec_selection_gamma and the vertex-weld join path use. Both Contexts hold one pointer to the single Session member, so CalcMMMatrix writes and GetMMMatrix reads stay one canonical owner; no new State is created.
* The admitted native-gamma-display fixture already composes this by using one local matrices State for both its run and display calls; the connected display callback was the only one built without the pointer.
* Verified: make -j10 build/sadx-native exits 0. native-gamma-display stays 106 draws and 3060 vertices with 1 shadow draw of 6; suppressing the arm submit drops it to 98 draws and restoring brings back 106. native-gamma-binding and native-gamma-effects exit 0.
* Verified: provenance exits 0 after regenerating the stale symbol database; readability, layers and profile patches exit 0.
* Not reached: the idle preview leaves gun and laser modes at zero, status bit 1024 clear, animation not 69 and game mode 12, so hover attachment, gun action, laser target, headlight fade and paused shadow stay cold named seams.
* Not run: full gate. Next: recover native_gamma_update_laser_mode in the Gamma exec, then the next display phase.
### 2026-11-30 — one CharBubble owner judged by its existing oracle (J/R, no gate)

* Correction to the 2026-11-29 CharBubble entry: the row +0x34 roll threshold is 0.4 for groups 0 to 3 but 0.3 for Amy's group 4 variant 2 (0x3e99999a). The earlier claim that variant 2 always rolls at 0.4 was wrong; the new char-bubble unit proves both 0.3 and 0.4 boundaries.
* Outcome: one canonical CharBubble module now serves the shipped CharacterSelect adapter and the existing oracle. The duplicate player_auxiliary_effect module and its fixture-only task field are deleted, so each of the four source entries has one annotation owner.
* Changed: char_bubble keeps the readable typed work but reads the imported five-group table; group ids and the three per-variant thresholds come from the emitted table, decoded from the pinned 0x9275a0 bytes. PlayerFacts optionals are gone; missing registry, secondary-mode, shadow, animation-frame and random facts are adapter boundaries. The real delete loop and sprite display walk moved into the module.
* Verified: make -j10 build/sadx-native exits 0. oracle-player-auxiliary-effect is the unchanged partial: 12 profiles of 43 cases with zero state, boundary, callback or control mismatches and the same five flag partials. oracle-player-startup is unchanged at 167 cases and 77 flag partials.
* Verified: char-bubble, player-startup, player-initialization and player-underwater units exit 0. The boundary run exits 0 at frame 1332, stop native_knuckles_child_b, title hash c7d02f64 and semantic state passed.
* Verified: readability, layers, profile patches, global owners, constexpr tables and repository hygiene exit 0. Provenance reports only the inherited 0x3b22dc0 two-byte overlap and the worktree's missing ignored counterpart evidence.
* Limits: the table is an emitted typed source table checked against the same asset bytes by the unit, not an append to the character pack; the decoder stays for the oracle and unit. The frontier stops before the CharBubble exec, so the first tick is proved by the unit and the oracle prefix, not the connected frame.
* Judge inputs for root: char_bubble.{hpp,cpp}, char_bubble_table.{hpp,cpp}, tools/emit/emit_char_bubble_table.py, native_selection_preview.cpp, task.{hpp,cpp}, guest task/player references, player_startup.cpp, tests/probes/native_player_auxiliary_effect_probe.cpp, tests/unit/char_bubble.cpp, tests/unit/manifest.tsv, the eight verify_original scripts whose native_sources named the deleted files, reference/symbols/overrides.tsv, reference/symbols/legacy-identifiers.json, reference/constexpr-table-review.json, native-sources.txt and Makefile.
* Next: recover the CharBubble spawn body 0x4a04c0 and the node chain update 0x4a0270, then the sprite renderer 0x4072f0, so the connected frontier can pass native_knuckles_child_b.

### 2026-11-30 — Gamma exec laser-mode history update (J/R/S, no gate)

* Outcome: Gamma's repeated exec update runs one more source step. The private-asset CharacterSelect frontier stays at exit 1 frame 1333, but the stop moves from native_gamma_update_laser_mode to native_gamma_process_action; the title-frame image hash e1a19967 and semantic state are unchanged, and no CharacterSelect frame is presented.
* Identity: GammaUpdateLaserMode 0x4c3780 is a sixteen-word input delay line at E102WK+0x1f4. It copies old slot i+2 into slot i, appends the current NormalizedAnalogs pair at slots 14 and 15, and in laser mode three writes the shifted pair back to that player's shared input.
* Changed: new gamma_laser_mode core (over the history slots and the shared analog owner) plus its binding to the actual E102WK arena and Input::normalized_analogs; no new state owner.
* Verified: make -j10 build/sadx-native exits 0. gamma-laser-mode unit exits 0. The original oracle compares all 16 history words and all 16 analog words over 532 cases with zero mismatches; all five mutants are caught (shift, append order, writeback slot, unconditional writeback, wrong player).
* Verified: native-gamma-binding, native-gamma-effects and native-gamma-display exit 0; display stays 106 draws and 3060 vertices with one shadow draw of 6. gamma-target-effects passes 83 of 83, and gamma-gun-effects passes 76 plus 64 holdout cases, all with zero mismatches. Provenance, readability, layers and profile patches exit 0.
* Correction: 0x481460 (GammaProcessAction) is the entry and damage prefix plus per-mode dispatch (jump table 0x483344); its mode-one case 0x481546 is the stand checker chain, so the task item three wording belongs to 0x481460, not 0x47fb90. 0x47fb90 (GammaUpdateActionState) is a short pause and cancel routine (time HUD, modes 0x31 and 0x33, time zero, extra+5 and +8, event cancel, mode 0x31 store, effect 0x5a1).
* Not run or unverified: no full gate. The mode-one checker chain stays named seams: 0x480870, 0x480e70, 0x480730, 0x47f130, then 0x442680 and 0x442570, then 0x43bdc0; each is a 150 to 260 instruction state machine with its own callees. The mode-one body and 0x47fb90 remain behind that flag.
* Next: recover the GammaProcessAction entry prefix and the mode-one checker chain, then the GammaMain mode-one body (PGetRotation, PGetAcceleration, PGetSpeed, PSetPosition, SetUpDirectionAndThings, 0x47f760).
* Evidence: reference/production-integration-20261110/dossiers/gamma-frame2-exec.disasm.txt; new inputs tools/oracles/verify_original_gamma_laser_mode.py, tools/oracles/mutate_gamma_laser_mode.py and tests/probes/native_gamma_laser_mode_probe.cpp.
### 2026-11-30 — shared face chain: event face, morph walk and blend (J/S, no gate)

* Outcome: the shared CharacterInitializationEffect face chain now has recovered bodies. The connected private-asset CharacterSelect frontier is unchanged at exit 1, frame 1332, stop native_knuckles_child_b, title hash c7d02f64 with semantic state passing; no CharacterSelect frame is presented because the effect is not reached.
* Changed: UpdateEventFace 0x418860 with GetFaceNumber 0x418730 and SetFaceTable 0x4187f0 live in player/event_face; MorphFaceObjects 0x4404d0 and BigMorphVertices 0x4385b0 live in player/face_morph; the shared FACETBL table at 0x91d010 is emitted as typed rows in player/face_table. The five actor effect adapters now run modes 1..4 through them instead of missing seams; the event name strings stay unimported, so the source null-dataPtr fallback is the native path.
* Verified: make -j10 build/sadx-native exits 0. knuckles-initialization-effect, native-amy-assets, native-big-assets, native-miles-assets, sonic-initialization-native and the new event-face unit exit 0.
* Verified: oracle-big-morph-vertices is partial, not pass: 715 development and 200 holdout cases have zero value mismatches; only x87 precision flags differ (638). All five mutants are caught. The separate holdout cohort was run.
* Verified: the frontier boundary run exits 1 at frame 1332, stop native_knuckles_child_b, title c7d02f64, semantic state passed. Provenance, readability, layers, profile patches, constexpr tables, global owners and repository hygiene exit 0.
* Limits: the face-name strings EV_SetFace installs are not imported; the recovered reader sees a null name and the source neutral/alternate random choice. The frontier does not reach the effect, so the walk is proven by units and the blend by the oracle, not by a connected frame.
* Judge inputs: tests/probes/native_big_morph_vertices_probe.cpp, tools/oracles/verify_original_big_morph_vertices.py, tests/fixtures/big_morph_vertices_mutants.json, tests/unit/event_face.cpp, tools/emit/emit_face_table.py, reference/oracle-reports/big_morph_vertices.json, reference/constexpr-table-review.json, reference/symbols/overrides.tsv, tests/unit/manifest.tsv and native-sources.txt.
* Next: the Knuckles ChildTaskB and the remaining effect children; the event face-name string importer; then the frontier stops beyond native_knuckles_child_b.

### 2026-11-30 — Gamma time-over action-state transition (J/R/S, no gate)

* Outcome: GammaUpdateActionState 0x47fb90 now runs its recovered time-over and cancel body. The private-asset CharacterSelect frontier is unchanged at exit 1, frame 1333, stop native_gamma_process_action, title-frame hash e1a19967 and semantic state passing; no CharacterSelect frame is presented.
* Identity: the routine declines while the timer HUD is off, the mode is already MD_E102_TIMEOVER1 (0x31) or MD_E102_KILL (0x33), the course clock is nonzero, E102WK beam_num is positive, E102WK generaltimer is below sixty, EV_CheckCansel returns one, or the task id is three. Otherwise it stores the prior-mode time-over action (0x46 ground run, 0x47 water run, 0x45 default), enters 0x31, calls KillHimP with the task player index, stops that task sounds, plays tone 0x5a1 when the cached event flag is clear, and changes a locked laser mode three to four.
* Changed: a new gamma_action_state core runs over task mode, E102WK laser mode, beam_num and generaltimer, the cached HUD, time and event flags, and four scripted callees; the native binding borrows the actual E102WK allocation, the player requested-animation word and the task view. KillHimP, dsStop_id and dsPlay_oneshot stay named seams; dsPlay_oneshot reuses the existing play_effect sink.
* Asm: verified 0x47fb90 to 0x47fc53 from the pinned exe. IsTimeZero 0x426690 reads TimeFrames, TimeSeconds and TimeMinutes; EV_CheckCansel 0x42fb00 returns whether the event task pointer is set; KillHimP 0x440cd0 indexes playertwp by the task byte; dsStop_id 0x424240 scans sound slots by task id; dsPlay_oneshot 0x423d70 carries tone 0x5a1.
* Verified: make -j10 build/sadx-native exits 0. The gamma-action-state unit exits 0. The oracle compares the return value, task mode, E102WK laser mode, playerwk plus 0x124 and the call trace over 307 development and 1,075 holdout cases with zero mismatches; all seven mutants are caught and verdict.py reports pass.
* Verified: native-gamma-binding, native-gamma-effects and native-gamma-display exit 0 with 106 draws and 3,060 vertices; oracle-gamma-laser-mode is the unchanged pass with 532 cases; the boundary run exits 1 at frame 1333 with stop native_gamma_process_action and the same title hash.
* Verified: provenance, readability, layers and profile patches exit 0; provenance needed the ignored amy-rose counterpart evidence in this worktree.
* Limits: KillHimP, dsStop_id and dsPlay_oneshot are not recovered, so a reached routine would stop at native_gamma_action_state_kill_player; the frontier stops earlier at process_action.
* Judge inputs for Root: the two new source files, the probe, the unit and its manifest row, the verifier and mutant scripts, the Makefile rule, native-sources, the overrides reason, and the gamma_selection_core and native_gamma_binding changes.
* Next: recover GammaProcessAction 0x481460 and the mode-one checker chain, then the general timer arena owner and the three callees.

### 2026-11-30 — GammaProcessAction entry prefix and mode-one stand chain (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier stays at exit 1 frame 1333, but the stop moves from native_gamma_process_action to native_gamma_analog_input; title hash e1a19967 and semantic state are unchanged. No CharacterSelect frame is presented.
* Changed: GammaProcessAction 0x481460 now runs the recovered entry/damage prefix and mode dispatch in the Gamma core: the Chao branch, the item high bit, the wait timer, GammaCheckDamage with its cart guard, the 0x800 hurt reaction and the ring scatter, then a per-mode switch with the mode-one stand chain in source order.
* Layout: the recovered body is its own game-tier file src/player/gamma_process_action.cpp, listed in native-sources.txt, so the existing gamma-selection-core probe keeps stubbing process_action and its oracle and seven mutants stay unchanged; the MD_E102 mode enum moved to gamma_selection_modes.hpp.
* Checkers: GammaCheckNextAction, CheckFall, CheckJump and CheckGrab each return zero through a source-proven preview guard (idle event work, low status bits, JumpAllowed lock/button, GrabButtons 0x402), and the Chao pickup/action pair returns zero outside the four garden stages. GetAnalog stays the first named seam.
* Guards cited from capstone: 0x4146b0 stage set, 0x47f0a0 player/hurt/attr/cart, 0x480870 ewp mode/path and kNextAction, 0x480e70 status bits, 0x480730 JumpAllowed, 0x47f130 GrabButtons, 0x442680/0x442570 IsLevelChaoGarden. The dossier is gamma-process-action-checkers.disasm.txt and the overrides rows use gamma-process-action-capstone.
* Verified: make -j10 build/sadx-native exits 0. native-gamma-binding, native-gamma-effects, native-gamma-display, gamma-laser-mode, gamma-effects, gamma-target-effects and gamma-gun-effects units exit 0; display stays 106 draws and 3060 vertices with one shadow draw of 6.
* Verified: oracle-gamma-laser-mode 532 cases and zero mismatches; gamma-target-effects 83 of 83 and gamma-gun-effects 76 plus 64 holdout cases with zero mismatches. Provenance, readability, layers, profile patches and global owners exit 0.
* Limits: the analog/speed walk gate at 0x481601 and GammaUpdateActionState 0x47fb90 sit behind native_gamma_analog_input. Modes other than one and 0x3c stay dispatch seams; the Chao setup, the damage transition bodies and each checker body remain named seams.
* Next: recover GetAnalog 0x43bdc0 composition for the Gamma context, then the analog/speed walk gate and 0x47fb90.
* Evidence: reference/production-integration-20261110/dossiers/gamma-process-action-checkers.disasm.txt; build/gamma-process-action-frontier.json.

### 2026-11-30 — Actor children batch gate green; frame 1332 completes (I+J)

* Outcome: frame 1332 now completes the whole exec and display schedule for every preview actor and child task. The presented image is the title to CharacterSelect crossfade with the character labels ghosting in. The run advances to frame 1333 and stops at native_gamma_analog_input. The settled CharacterSelect screen is not presented yet.
* Changed: CharBubble is one table-driven owner judged by its original oracle; every actor's effect, jiggle, direct-ahead and auxiliary children run; Miles fade morph and the shared face morph chain submit through one morph owner each; Gamma laser history, pause/cancel and process-action prefix recovered.
* Oracles: morph-core and gamma-laser-mode and gamma-action-state pass. Sonic and Miles jiggle, BigMorphVertices and CharBubble are partial with values matching and only x87 precision flags differing (887, 766, 638 and 5 per profile). An independent review found the CharBubble duplicate owner and Amy threshold defects before the gate; both are fixed and the retirement is recorded in the source-lineage ledger.
* Gate: make -j10 gate exit 0, 359 native programs, 659 Python tests, recorded at reference/production-integration-20261110/children-batch-gate.json. Judge inputs registered with reference/production-integration-20261110/children-batch-judge-evidence.json.
* Next: compose GetAnalog for the actor contexts, then Gamma mode-One body and each actor's repeated update toward the settled CharacterSelect frame.

### 2026-11-30 — Gamma analog input and stand-chain end (J/R/S, no gate)

* Outcome: the private-asset CharacterSelect frontier stays at exit 1 frame 1333 with title hash e1a19967 and semantic state passing, but the stop moves from native_gamma_analog_input to native_gamma_unrecovered_mode. Gamma mode stays 1, no gate stores fire, and no CharacterSelect frame is presented.
* Changed: GetAnalog now runs through the canonical recovered get_player_input owner. The preview binding builds one borrowed PlayerInputRuntime from the existing session stage, act, player number, normalized analogs and player no-control timers; there is no second input state. GammaProcessAction mode 1 now runs the active-analog walk store (mode 2, request 1), the contact-normal/speed slide store (mode 13, request 20) and the water-run attribute store (mode 33, request 0x2c) with the E102WK se_flag cancel boundary.
* Verified: make -j10 build/sadx-native exits 0. native-gamma-binding, native-gamma-effects and native-gamma-display units exit 0; display keeps 106 draws, 3060 vertices and one shadow draw of 6. gamma-target-effects passes 83, gamma-gun-effects passes 76 plus 64 holdout cases, gamma-action-state passes 307, gamma-laser-mode passes 532, all with zero mismatches. gamma-selection-core stays partial at 1422 cases and 498 flags. Provenance 0, readability 0 regressions, layers 0, profile patches 0, constexpr 0, global owners 0, hygiene 0.
* Limits: no full gate and no push. check_judge only reports this worktree's missing ignored oracle-report inputs; no protected input was edited. The GammaMain mode-one body at 0x4837b4 is captured in the dossier but not dispatched: run() still calls the probe-stubbed unrecovered_mode, because adding a ground_mode seam changes the protected selection-core probe/judge pair, which this packet may not edit. Shared P* owners exist for acceleration (player_acceleration_ground), speed (player_speed/run_player_movement) and position (player_position); rotation (0x44bb60) and reset (0x43ee70) are template bodies in sonic_player_internal.hpp, and 0x47f760 is Gamma-specific and unrecovered.
* Next: with an authorized judge step that stubs the new mode-one seam in the selection-core probe, dispatch the mode-one body over those owners; the frontier then advances past native_gamma_unrecovered_mode to the next actor's frame-2 stop.

### 2026-11-30 — GammaMain mode-one dispatch and ground seams (J/S, no gate)

* Outcome: Gamma mode 1 no longer stops as an unrecovered mode. The private-asset CharacterSelect frontier stays at exit 1 frame 1333 with title hash e1a19967 and semantic state passing, but the stop moves from native_gamma_unrecovered_mode to native_gamma_ground_rotation.
* Changed: the selection core declares a ground_mode seam and run dispatches Mode::Stand to it; the probe stub keeps the exact 0x4835ca source boundary. The binding records the six calls in source order: PGetRotation, PGetAcceleration, PGetSpeed, PSetPosition, PResetPosition and the Gamma-specific 0x47f760 tail.
* Verified: oracle-gamma-selection-core stays partial-identical at 1422 cases, 0 value failures and 498 FP flags; all 7 mutants are caught. native-gamma-binding, native-gamma-effects and native-gamma-display units exit 0; display keeps 106 draws, 3060 vertices and one shadow draw of 6. gamma-laser-mode 532, gamma-action-state 307, gamma-target-effects 83 and gamma-gun-effects 76 plus 64 holdout cases still report zero mismatches.
* Limits: none of the six leaves composes yet without a new owner. Rotation needs a production PlayerRotationConstants plus the passive/regular yaw owners; acceleration and speed need the renderer's player coordinates and the floor constants; position needs a PlayerPositionCollisionScene adapter and the normal/hold/reaction callees; reset needs copy_local_speed over the same coordinates; 0x47f760 calls the unnamed 0x788d40 vector helper. The probe edit is a judge input for the root.
* Provenance 0, readability 0 regressions, layers 0, profile patches 0.
* Next: add the rotation-constant and player-coordinate owners and the collision-scene adapter, then compose the leaves in the recorded order.

### 2026-11-30 — Shared ground physics owners and Gamma leaves 1-3 (J/S, no gate)

* Outcome: Gamma mode 1 now runs rotation, acceleration and speed through shared owners. The private-asset CharacterSelect frontier stays at exit 1 frame 1333 with title hash e1a19967 and semantic state passing, but the stop moves from native_gamma_ground_rotation to native_gamma_ground_position.
* Changed: src/player/player_physics_constants owns the shared rotation, floor-angle, position, axis and projection tables plus the bypass CRT inverse runtime. src/player/player_ground_physics composes the passive, regular, blended and attribute rotation owners and installs them for one PGetAcceleration call; the maintained native seams remain when no composition is installed. Display exposes its existing sine/matrix owner as PlayerCoordinates instead of creating another state.
* Changed: GroundAdapter reuses sonic::detail::ground_input for PGetRotation and copy_local_speed for PResetPosition; PGetAcceleration and PGetSpeed use the shared owners. PResetPosition is wired but behind the position stop.
* Verified: make -j10 build/sadx-native exits 0. native-gamma-binding and native-gamma-effects exit 0 with the main-checkout private assets; native-ground-acceleration exits 0. gamma-selection-core is partial-identical at 1422 cases, 0 value failures and 498 FP flags; gamma-laser-mode 532, gamma-action-state 307, gamma-target-effects 83 and gamma-gun-effects 76 plus 64 holdout cases pass.
* Checks: readability, layers, profile patches and global owners exit 0. Provenance reports only the pre-existing missing reference/inventory-raw/amy-rose.json and the guest 0x3b22dc0/1 owner overlap.
* Limits: no full gate, push or judge-manifest edit. PSetPosition still has no native PlayerPositionCollisionScene adapter over collision_component plus the ordinary-collision/hold/reaction owners; that is why the frontier stops at native_gamma_ground_position and reset/tail are not reached. Direction reset, projected-input axes and alternate/event acceleration remain named seams.
* Next: build the position collision-scene adapter and the ordinary-collision owner, then the reset and 0x47f760 tail.

### 2026-11-30 — Gamma ground position, reset and tail (J/S, no gate)

* Outcome: Gamma's mode-one ground body now runs to completion. The private-asset CharacterSelect frontier moves from the exec stop native_gamma_ground_position to the next actor's frame-2 stop native_big_check_damage, still exit 1 at frame 1333 with title hash e1a19967 and semantic state passing; no CharacterSelect frame is presented.
* Identity: PSetPosition 0x44cdf0 was already recovered as set_player_position; this step builds its live scene. The frame-1333 collision work has flags 0x8000, hit count 0 and info count 3, so the ordinary 0x449500 pass takes only initial_scene and the empty-land early exit: contact offsets, reset sweep, empty broadphase, then position plus world speed and attributes zero.
* Changed: a native scene composition over the real owners runs the recovered dispatcher for the reached empty-land path and names the contact-response, floor-transform and aim seams. New native constant owners hold the contact-initializer, material, broadphase and eight parameter-row values. The binding builds the collision work view from the live component plus the empty landscape, and PResetPosition executes after position.
* Tail: 0x47f760 compares the gravity/floor-normal inner product against two cosine gates and advances the idle timer and stand animation; the reached preview takes the second gate and increments idle. The stand action and slope-aim vector stay named seams.
* Verified: make -j10 build/sadx-native exits 0. gamma-selection-core is partial-identical at 1422 cases, 0 value failures and 498 FP flags; gamma-laser-mode, gamma-action-state, gamma-cursors, native-gamma-binding, native-gamma-effects and native-gamma-display pass; collision-component and collision-shapes pass.
* Verified: new player-contact-constants, gamma-ground-tail (six branches) and player-scene-position-composition units exit 0. Provenance, readability, layers, profile patches and global owners exit 0.
* Limits: no full gate or push. The new composition and tail modules record their initial readability debt (legacy contact/player field names) in the ratchet baseline; renaming about 300 references is out of scope. Hit-work scene mapping is minimal because the reached hit count is zero.
* Judge inputs: src/player/player_scene_position_composition.{hpp,cpp}, src/player/gamma_ground_tail.{hpp,cpp}, src/player/player_physics_constants.{hpp,cpp}, src/game/game_bootstrap.hpp, src/runtime/native_gamma_binding.cpp, native-sources.txt, tests/unit/{player_contact_constants,gamma_ground_tail,player_scene_position_composition}.cpp, tests/unit/manifest.tsv and reference/readability-baseline.json.
* Next: recover Big's check-damage frame-2 stop, then the remaining actor frame-2 bodies.

### 2026-11-30 — Big frame-two stand checker chain and fall transition (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier no longer stops at native_big_check_damage. Frame 1333 completes the Big stand chain and now stops at the named fall body seam native_big_fall_body, still exit 1 with title hash e1a19967 and semantic state passing; no CharacterSelect frame is presented.
* Changed: the seven stand checkers run in source order in the Big binding with their exact reached guards. BigCheckDamage returns zero through the cart, miss, next-action, mode-range and attribute guards. BigCheckNextAction returns zero on a clear 0x1000 bit and recovers the reached sub-mode 0x0c PLON store. BigCheckWaterEntry returns zero at the rod, jump-button and water-attribute guards. BigCheckJump, BigCheckGrab and BigCheckAttack return zero at their button and stage gates.
* Transition: the checker that actually fires is BigCheckFall. The preview warmup is one on frame 1333, so the display SetInputP has not run and the next-action bit is clear; fall stores MD_BIG_FALL and request 0x0e. The next-action PLON path is recovered from capstone but not reached on this run.
* Dispatch: big_selection_core adds the mode-eight case to the run switch and the mode-eight next-action, water and ground gate to update_action_state; the fall body itself stays a seam. The Big context gains borrowed held, jump, attack and grab masks.
* Verified: make -j10 build/sadx-native exits 0. native-big-assets, native-big-display with 55 draws and 2,947 vertices, player-underwater and character-shadow exit 0. Provenance, readability, layers and profile patches exit 0 with zero regressions and zero unhandled overlaps.
* Limits: the fall body seam stops before PGetRotation, so the mode-eight ground body and the PLON transition are unexercised. No new oracle, gate or push. The provenance annotations keep the current symbol-database placeholder names BigStandCheckA..F while the native names are semantic.
* Next: expose the shared ground adapter and compose the Big mode-eight PGetRotation, PGetAcceleration, PGetSpeed, PSetPosition and PResetPosition over the Gamma player_ground_physics owners instead of duplicating them.
### 2026-11-30 — Big mode-eight fall body and dispatch table (J/R/S, no gate)

* Outcome: Big's fall body now runs. The private-asset CharacterSelect frontier moves from native_big_fall_body to native_big_set_motion_failed, still exit 1 at frame 1333 with title hash e1a19967 and semantic state passing; no CharacterSelect frame is presented.
* Dispatch: BigTheCat 0x490a00 reads the mode again at 0x490b30 and dispatches through the 0x49143c jump table (0..0x3a). Mode one is the ground body 0x490ca6 (PGetRotation, PGetAcceleration, PGetSpeed, PSetPosition, PResetPosition, BigStandTail 0x48ba80). Modes 4, 8 and 23 share the fall body 0x49106b.
* Correction: mode eight is not the ground sequence. It runs PResetAngle 0x443ad0, then PResetAccelerationAir 0x44bd70 and, when zero, PGetAccelerationAir 0x44b9c0, then PGetSpeed 0x443f50, PSetPosition 0x44cdf0 and PResetPosition 0x43ee70.
* Changed: new game-tier player_reset_angle recovers PResetAngle over the canonical PConvertVector pair and the bootstrap gravity-angle owners. The fall body composes PGetAccelerationAir, PGetSpeed, PSetPosition and PResetPosition through the same shared owners Gamma uses; PResetAccelerationAir keeps its reached zero guard and names the positive-island body.
* Verified: make -j10 build/sadx-native exits 0. player-reset-angle unit exits 0; native-big-assets and native-big-display (55/2947) and player-underwater and character-shadow exit 0; gamma-selection-core, gamma-laser-mode, gamma-action-state and native-gamma-binding/effects/display unaffected. Provenance, readability, layers and profile patches exit 0.
* Limits: no full gate, oracle or push. The next stop is the common-tail set_motion animation update, which resolves the fall action 0x0e motion payload outside the private importer's reached constructor closure; that is an asset-import boundary, not the fall physics.
* Next: extend the Big fall action motion import closure, or recover the animation transition binding, so the common tail passes native_big_set_motion_failed.

### 2026-11-30 — Amy frame-two stand chain, fall body and transition draw (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_amy_check_damage to native_knuckles_check_next_action, still exit 1 at frame 1333 with title hash e1a19967 and semantic state passing; no CharacterSelect frame is presented.
* Changed: AmyCheckDamage now returns zero for the absent-player, hurt-bit/0x10000-attribute and mode-0x30 guards. AmyCheckNextAction runs the recovered event move/path prefix and the kNextAction gate. AmyCheckFall stores MD_AMY_FALL and request 0x12 when the low status bits are clear; the drop-off, jump, grab, handle, balance and hat checkers take their held-mask and free-byte guards.
* Fall body: MD_AMY_FALL runs PResetAngle, the conditional PResetAccelerationAir/PGetAccelerationAir pair, PGetSpeed, PSetPosition and PResetPosition over the shared owners, then the common tail. The transition frame draws the allocated generated action through the recovered ds_ActionClipNoScale instead of the seam.
* Import: append-only recipe 18 (fall request 0x12, declaration 6, marker 0x50000060) after the existing Amy rows; the canonical pack prefix stays byte-identical and the other recipes keep explicit unavailable boundaries.
* Verified: make -j10 build/sadx-native exits 0. native-amy-assets, player-underwater and character-shadow units exit 0. Readability, layers and profile patches exit 0. Provenance exits 1 with only the pre-existing amy-rose inventory gap and the guest 0x3b22dc0/1 overlap. Constexpr tables exits 1 with 21 pre-existing drifted reviews, unchanged from HEAD; the kStageWords evidence row was refreshed for the moved line.
* Limits: no full gate, push or judge-manifest edit. The mode-one ground leaves get_rotation/get_acceleration are compiled and copied from the Gamma owners but unreached on this frame. The generated-action draw has no dedicated oracle; it is proved only by the frontier advancing and the unchanged title/semantic state.
* Next: recover KnucklesCheckNextAction, then the remaining actor frame-two stops.

### 2026-11-30 — Knuckles frame-two stand chain and fall body (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_knuckles_check_next_action to native_miles_check_next_action, still exit 1 at frame 1333 with semantic state passing and title-frame hash e1a19967; no CharacterSelect frame is presented.
* Changed: KnucklesCheckNextAction runs the event move/path prefix and the kNextAction gate, with the reached smode 0x0c store (mode 0x10, request zero, task pitch/roll and both speed owners cleared). KnucklesCheckFall stores MD_KNUCK_FALL 9 and request 0x13 when the low status bits are clear; the soft-landing 0x100 branch stores mode 6 and the held-object branch stays a seam. CheckDig now tests the source playerwk+0x04 equipment bit, and CheckJump, CheckGrab and CheckAttack take their held-mask and disable-control guards. GetAnalog composes the canonical input owner from the same borrowed PlayerInputRuntime the other actors use.
* Fall body: MD_KNUCK_FALL runs PResetAngle, the conditional PResetAccelerationAir/PGetAccelerationAir pair, PGetSpeed, PSetPosition and PResetPosition over the shared ground owners, then the common tail. Warmup is 1 on frame 1333, so the preview has not injected kNextAction/smode 0x0c; the fall transition fires as it did for Big and Amy.
* Import: append-only recipe 19 (fall request 0x13, declaration 6, marker 0x50000060) after the existing Knuckles rows; the canonical pack prefix stays byte-identical (67144379) and the other recipes keep explicit unavailable boundaries.
* Verified: make -j10 build/sadx-native exits 0. native-knuckles-assets, knuckles-heat-attack, knuckles-initialization-effect, knuckles-child-b, player-underwater and character-shadow units exit 0. Provenance, readability, layers, profile patches and constexpr tables exit 0.
* Frontier: build/knuckles-frame2-frontier.json; the Knuckles actor is mode 9 with position y -0.08 and the stop is Miles frame two. The boundary check's pinned outgoing-title hash is the older c7d02f64, so that image assertion does not pass on the advancing crossfade; the stop, frame, exit and semantic state are the observed facts.
* Limits: no full gate, push or judge-manifest edit. The mode-nine update_action_state body and every other kNextAction sub-mode stay named seams; they are not reached on frame 1333.
* Next: recover Miles' frame-two stand chain, then the remaining actor stops.

### 2026-11-30 — Miles frame-two stand chain, fall body and recipe import (J/R/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_miles_check_next_action to the next actor's stop sonic_controls, still exit 1 at frame 1333 with semantic state passing and title-frame hash e1a19967; no CharacterSelect frame is presented.
* Changed: MilesCheckNextAction runs the event move/path prefix and the kNextAction gate; check-damage takes the task-id-two guard; MilesCheckJump takes the disable-control and jump-mask guards; GetAnalog composes the canonical input owner over the same borrowed runtime.
* Transition: the frame-1333 Miles task status is zero, so MilesCheckFall fires and stores MD_MILES_FALL and request 0x13. MD_MILES_FALL runs PResetAngle, the conditional air-reset pair, PGetSpeed, PSetPosition and PResetPosition over the shared ground owners, then the common tail.
* Mode one: the ground rotation, acceleration, speed, position and reset leaves and the 0x459bf0 tail over the shared player ground owners. The tail gates on the source attenuation constants 0x11c7 and 0x2000; its slope-aim and stand-request/voice branches stay named seams.
* Import: append-only Miles recipe 19 (fall request 0x13, declaration 13, marker 0x500000d0); the canonical pack prefix stays byte-identical (67144379) and the other recipes keep explicit unavailable boundaries.
* Verified: make -j10 build/sadx-native exits 0. native-miles-assets keeps 102 draws and 10557 vertices, and player-underwater, character-shadow and view-check exit 0. Readability, layers, profile patches, constexpr tables, global owners and hygiene exit 0. Provenance exits 1 with only the pre-existing amy-rose inventory gap, the guest 0x3b22dc0/1 overlap and the missing native-counterparts file.
* Frontier: build/miles-frame2-frontier.json; the actor states show Miles at id 1, player index 1, character 2 and status 0. The boundary check's pinned outgoing-title hash is the older c7d02f64, so that image assertion does not pass on the advancing crossfade; the stop, frame, exit and semantic state are the observed facts.
* Limits: no full gate, push or judge-manifest edit. The next-action sub-mode jump table, the fall soft-landing/held branches and the stand tail's unreached callees remain named seams.
* Next: recover Sonic's frame-two controls body, then the remaining actor stops.
### 2026-11-30 — Sonic frame-two exec prefix, stand chain and mode-one bodies (J/S, no gate)

* Outcome: Sonic's repeated-update exec now runs its entry prefix, the Stand action chain, the reached ground or fall body and the shared common tail, proven by a two-tick native callback witness. No CharacterSelect frame is presented; the Miles stop is untouched.
* Mapping: SonicTheHedgehog 0x49a9b0 prefix calls CheckEditMode then Sonic_Act1 0x496f50; the mode dispatch jump table is 0x49bfbc and the common tail starts at 0x49be04 (PSetMotion 0x49be0b). Mode one is 0x49ad2d (PGetRotation, PGetAcceleration, PGetSpeed, PSetPosition, PResetPosition, idle animation 0x491660). Modes 8, 12 and 29 share the fall body 0x49b324 (PResetAngle, conditional PResetAccelerationAir/PGetAccelerationAir, PGetSpeed, PSetPosition, PResetPosition).
* Changed: body() classifies MD_SONIC_JUMP/FALL/HFLL as a Fall body; dispatch runs the shared common tail for every non-initialize mode instead of stopping. The binding composes PSetPosition over set_player_position plus position_player_in_scene, PResetAngle over reset_player_angle, the passive/regular/blended rotation owners over PlayerGroundPhysics, and the PGetAcceleration composition when the session input owner is present. The common tail is factored out of initialize_model so mode zero keeps the exact frame-1332 order.
* Input: exec_selection_sonic borrows one PlayerInputRuntime, the bootstrap gravity, and the engine pad held/pressed words plus the five source button masks; the stand checkers read them through the existing pad/GetAnalog path.
* Verified: make -j10 build/sadx-native exits 0. New sonic-frame2-native drives exec twice: init reaches sonic_display_palette with mode 1, the natural update stores MD_SONIC_FALL 12 and reaches display palette through the fall body and common tail, and the grounded update runs the ground body to the Sonic idle-animation seam. sonic-model-native, sonic-initialization-native, sonic-animation-integration, native-editor-binding, sonic-controller-native and sonic-physics-capture-native exit 0. oracle-sonic-model is partial-identical: 80 cases, values match, 34 flags. Layers, readability, profile patches and global owners exit 0; provenance reports only the pre-existing amy-rose gap and the guest 0x3b22dc0/1 overlap.
* Limits: no full gate, push or judge-manifest edit. The fall request 18 keeps current_animation zero in the canonical pack, so the append-only fall recipe payload remains a separate asset-import step. Sonic's idle animation 0x491660 and the shared PGetAcceleration direction-reset/projected-input branches stay named seams. The private-asset frontier was not run (no private assets in this worktree).
* Next: import the Sonic fall recipe payload, recover the idle-animation body, then continue past Miles to Sonic in the private-asset frontier.

### 2026-11-30 — Frame-two batch gate green; five actors complete frame 1333 (I+J)

* Outcome: Gamma, Big, Amy, Knuckles and Miles now complete their frame 1333 execs (stand chains, fall transitions to mode 8/9/10 with imported fall actions, shared ground physics and position). Sonic's frame-two exec runs its stand chain and fall body in the two-tick unit. The connected frontier stops at sonic_direct_ahead_event_flag, the Sonic direct-ahead child's second tick, still on the crossfade image.
* Fixed: the direct-ahead sensors used the opposite SubAngle sign for Sonic, Knuckles, Amy and Big, and the wrong half-turn boundary for Miles. All five now use the true 0x4383a0 owner; the new direct-ahead-sign unit fails on the old expressions.
* Oracles: gamma-laser-mode, gamma-action-state and morph-core pass. Sonic and Miles jiggle and BigMorphVertices are partial with values matching (887, 766 and 638 FP flags). Selection-core stays partial-identical at 498 flags after the ground_mode seam.
* Gate: make -j10 gate exit 0, 365 native programs, 659 Python tests, recorded at reference/production-integration-20261110/frame2-batch-gate.json. Three earlier runs failed only on stale fingerprints (test manifest markers, input-mod constants source hash, inventory evidence), each rebound with the constants oracle re-proved identical against the Input mod DLL.
* Next: Sonic direct-ahead second tick (event flag, camera/event modes), then Sonic idle animation and the remaining frame-two display pass toward the settled CharacterSelect frame.

### 2026-11-30 — CharBubble empty chain walk completes frame 1333 (J/S, no gate)

* Outcome: the CharBubble exec now runs its empty node chain and reaches the source wait increment. The private-asset CharacterSelect frontier moves from native_char_bubble_chain_update to native_miles_auxiliary_event_flag (list 2), still exit 1 at frame 1333 with semantic state passing and title hash e1a19967; no CharacterSelect frame is presented.
* Mapping correction: CharBubble_Main 0x4a2570 owns the chain walk inline after display; 0x4a0270 is the bubble anchor calculator and 0x4a01d0 is its Ninja point and vector transform, not a per-node updater.
* Changed: update reads the task list head after the missed-tick gate; a null head skips the unused anchor outputs and returns through the source wait increment, and a non-empty list stops at the existing chain boundary. The char-bubble unit now proves the empty walk, the 40 to 41 wait, the zero-wait wrap, the dry-spawn chain completion and the non-empty node seam.
* Node body: the non-empty list stays a named stop. Its velocity scale reads the uninitialised caller stack slot at esp plus 0x34 on the source instruction at 0x4a27e5 and no store to that slot exists in 0x4a2570; the 0x4a0270 anchor also needs the player event matrix. The empty path elides the anchor because its outputs are unused and its only side effect is a balanced Ninja matrix push and pop. No value was guessed.
* Verified: make -j10 build/sadx-native exits 0; build/char-bubble-test with the table asset exits 0. oracle-player-auxiliary-effect is partial-identical at 12 profiles of 43 cases with the same 5 flag partials; oracle-player-startup is unchanged at 167 cases and 77 flag partials.
* Verified: the frontier run keeps exit 1, frame 1333, semantic state passed and screenshot hash e1a19967. Readability, layers, profile patches and global owners exit 0; provenance reports only the inherited amy-rose inventory gap and the guest 0x3b22dc0 and 0x3b22dc1 overlap.
* Limits: no full gate, push or judge-manifest edit. check_judge reports tests/unit/char_bubble.cpp changed, as expected, plus the worktree's missing oracle-report inputs; root must record the new unit hash. The other actors' empty bubbles share this code and run in list order before the list-2 stop.
* Next: recover the non-empty node body or the Miles auxiliary event flag.

### 2026-11-30 — Sonic jiggle swing and quill deformation (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from sonic_jiggle_camera_swing to character_initialization_effect_event_work, still exit 1 at frame 1333 with semantic state passing and title hash e1a19967; no CharacterSelect frame is presented.
* Naming correction: the called 0x4c69f0 is a wind sway, not a camera; windtp is the Windy Valley quill wind object and is absent in the preview, so its early return leaves the source's zero offset.
* Changed: compute_swing recovers the reached swing block (world-rotated forward with Y cleared, njUnitVector length test, wind and speed lengths, the CRT random amplitude, VectorAngle against playerwk cstsp->tnorm, and the 65536 pitch phase), over the canonical PConvertVector, njScalor, VectorAngle, axis/projection constants and CRT rand owners.
* Changed: deform_quill_vertices recovers the three matrix-stack passes, thresholds -2.0, -1.2 and -0.6, the two-unit Y shift and the full/half/quarter rotations. The source's point and normal blocks are contiguous (verified in CHRMODELS), so the unreloaded third-pass cursors are the vertex normals; pass one and two both write the original model's points.
* Verified: make -j10 build/sadx-native exits 0. sonic-frame2-native, sonic-model-native, sonic-initialization-native, direct-ahead-sign and the new sonic-jiggle-branches unit exit 0; the unit proves model 8 stays unchanged, model 9 points and normals change, and the restore is exact.
* Verified: oracle-sonic-jiggle is partial-identical at 887 flag mismatches, values matching; oracle-sonic-model is partial-identical at 34 partials and zero failures. Readability, layers and profile patches exit 0; provenance keeps the inherited amy-rose gap and guest 0x3b22dc0/1 overlap.
* Limits: no full gate, push or judge-manifest edit. The non-null wind branch and the wind callee itself are not recovered because the preview has no wind task. The harness still pins the older outgoing title c7d02f64, so only the stop, frame, exit and semantic state are observed facts.
* Judge inputs: src/player/sonic_model.{hpp,cpp}, src/runtime/native_sonic_binding.cpp, tests/unit/sonic_jiggle_branches.cpp, tests/unit/manifest.tsv.
* Next: recover the initialization effect executor's event-work chain that now stops the frame.

### 2026-11-30 — Miles jiggle tail deformation (J/S, no gate)

* Outcome: Tails_Jiggle_Main's inline tail deformation now runs and the binding seam native_miles_jiggle_deformation is gone. With this worktree's private asset tree the CharacterSelect session still stops earlier at native_amy_child_c_mode (exit 1, frame 1333, title e1a19967, semantic pass), so the observed frontier is unchanged and the Miles seam is downstream of that stop.
* Mapping: after the angle store at 0x45b9df the source calls njUnitMatrix 0x7875f0 and njRotateZ 0x784fb0 on two globals (0x3c49cf8, 0x3c49c60) by the full and half tail angle. One point loop selects each vertex: Y below -2.9 uses the full matrix; Y above -1.65 with |Z| above 1.15 uses the half matrix; Y below -2.1 with X above 1.3 uses the half matrix. njCalcVector 0x784d60 transforms the offset input and the loop subtracts the same offset. Only points move; there is no normal pass or cursor continuation.
* Changed: deform_tail_vertices composes the shared scene GeometryState Arrays and NinjaMatrixPrimitives; the binding borrows the engine matrices and scene, picks model 2 or 3 from the action object and writes model 4 (the imported copy of model 2).
* Verified: make -j10 build/sadx-native rc 0. New miles-jiggle-deformation unit rc 0: source unchanged, far/mid/near changed, skipped vertices and restore exact, short destination refused. sonic-jiggle-branches and native-miles-assets (102 draws, 10557 vertices) rc 0.
* Verified: oracle-miles-jiggle partial identical at 766 flag mismatches, values match (verdict.py); readability, layers, profile patches, provenance and global owners rc 0.
* Frontier: build/frontier-miles-after/result.json is exit 1, frame 1333, stop native_amy_child_c_mode, screenshot e1a19967, semantic state passed. The harness still pins the older title c7d02f64.
* Limits: no full gate, push or judge edit. check_constexpr_tables already exits 1 on pre-existing stale evidence in the Miles/Amy/Knuckles bindings and was not touched. The stated base stop native_miles_jiggle_deformation was not reproducible here because the session stops at the earlier Amy child.
* Next: recover Amy's child_c_mode stop so the frontier can reach the Miles jiggle deformation.

### 2026-11-30 — Big child B rod chain and HUD guard prefix (J/S, no gate)

* Outcome: BigChildTaskB's mode-one rod chain and BigHud_DrawWeightAndLife's guard prefix are native; the seams native_big_child_b_mode and native_big_hud_draw are gone. The private-asset CharacterSelect frontier is unchanged at native_amy_child_c_mode, exit 1, frame 1333, semantic state passing, title hash e1a19967.
* Chain: 0x48c798..0x48c9ba clamps |mwp spd.y| against playermwp[index] spd.y, flags mwp ang_spd.z with 0x8000 or zero, applies the 0.2 dead zone with 0.98 damping, masks (v + 0x1000) and 0xfe00 for njCos, and stores trunc(spd.y * 0.2 * cos * 4096) to twp ang.z. It builds four njUnitMatrix plus njRotateX matrices and copies BIG_MODELS row 0 into row 1, rotating each vertex around the Y = 4 pivot through njCalcVector.
* Regions: a source Z below -8 uses the full rotation, above 8 its negation, between -8 and -4 the half rotation, between 4 and 8 the negated half, and the closed [-4, 4] interval is skipped. The source array is unchanged; the destination is the swapped model the common tail installs on object 27.
* HUD: BigHud_Main mode one tail-calls 0x46fb00, whose guards are IsTwinkleCircuit, MissedFrames, HideHud below zero, then global mode 10 with GetMiClearStatus. The task is created only for player index zero at 0x490c4d; the preview Big is index 4, so no HUD task exists and nothing is submitted.
* Verified: make -j10 build/sadx-native rc 0. native-big-assets rc 0; native-big-display keeps 55 draws and 2947 vertices; player-underwater and character-shadow rc 0; new big-child-b-chain and big-hud-guards units rc 0.
* Checks: readability, layers and profile patches rc 0. Constexpr tables keeps the same 14 pre-existing Amy/Miles/Knuckles evidence drifts measured in the main checkout. Provenance cannot resolve the committed counterpart evidence's absolute main-checkout paths from this worktree; the same source in main exits 0.
* Limits: no full gate, push or judge-manifest edit. Big child B runs after Amy child C, so the frontier does not exercise the binding live; the chain arithmetic and four Z regions are unit-proven. HideHud, IsTwinkleCircuit, ulGlobalMode and GetMiClearStatus stay guest-only, and the standard HUD and weight sprite body stays a named seam.
* Next: recover Amy child C so the frontier reaches Big's child B, then prove the rod chain on the live task.
### 2026-11-30 — Amy child B/C mesh-trail bodies (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_amy_child_c_mode to native_big_child_b_mode, still exit 1 at frame 1333 with semantic state passing and title-frame hash e1a19967; no CharacterSelect frame is presented.
* Changed: AmyChildTaskB regenerates AMY_MODELS row 1 into row 2 with the phase-driven full and half Z rotations; AmyChildTaskC calls CalcMMMatrix up to node 62 and steers AMY_MODELS row 3 into row 4 toward the node 61, 51, 62 and 52 positions. Both republish the swapped model and restore the original in their destructors.
* State: on frame 1333 both children are mode one and their gate passes, so both trail bodies run; child C only stopped earlier before because of task order. CalcMMMatrix and all four node reads succeed.
* Fixed: the persistent child calls captured the per-callback Context by reference; AmyEffectCalls and AmyChildCalls now borrow only session-owned players, scene, scheduler, bootstrap, display and matrix owners. The stale capture crashed child A once the trail bodies ran.
* Verified: make build/sadx-native rc 0. New amy-child-trails unit rc 0 covers the B clamp, decay, phase and angle, the region cutoffs and pivot, and the C direction, reference match, radius and dead zone. native-amy-assets, player-underwater and character-shadow rc 0.
* Verified: readability, layers and profile patches rc 0; provenance rc 1 with only the inherited amy-rose inventory gap and guest player_number overlap; constexpr tables rc 1 with the inherited Miles evidence drift.
* Limits: no gate, push or judge-manifest edit. No oracle: the matrix and geometry binding needs the live scene, so only the pure cores are hand-derived and unit tested.
* Next: recover Big ChildTaskB's mode-one body, the new frame-1333 stop.

### 2026-11-30 — Gamma next-action sub-mode and PLON dispatch (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_gamma_check_next_action_submode to native_gamma_display_event_animation, still exit 1 at frame 1334 with the crossfade advanced (screenshot c86ac042); no CharacterSelect frame is presented.
* Mapping: GammaProcessAction 0x480870 reads the task byte +1 as a signed sub-mode, rejects anything outside 1..50, then maps it through the 50-byte table at 0x480b64 into the 14-entry jump table at 0x480b2c. The preview's set_input stores 12, selecting entry 3 at 0x48094a.
* Changed: the reached entry stores MD_E102_PLON, request zero, copies motionwk2.ang_aim.x and .z into the task pitch and roll, clears both speed owners and masks the status high byte with 0xdb. The other sub-modes keep their no-op result or a named seam.
* Dispatch: GammaMain 0x483430 sends mode 0x0e straight to the shared tail at 0x48407b, so run() now runs only the common tail for PLON.
* Rename: the motion aim fields angle_x_at_1c and angle_z_at_24 become aim_pitch and aim_roll, removing four address-shaped identifiers from the binding.
* Verified: make -j10 build/sadx-native exits 0. native-gamma-binding, native-gamma-effects (private assets), native-gamma-display, gamma-selection-core, gamma-common-tail-binding and player-scene-position-composition units exit 0. oracle-gamma-action-state and oracle-gamma-laser-mode report zero mismatches; oracle-gamma-selection-core stays partial at 498 FP flags and oracle-gamma-effects at 559, both with zero value failures. Readability, layers and profile patches exit 0; provenance reports only the inherited amy-rose inventory gap and the guest 0x3b22dc0/1 overlap.
* Frontier: build/gamma-next-action-frontier-final/result.json is exit 1, frame 1334, stop native_gamma_display_event_animation and screenshot c86ac042. The harness pins Gamma mode one, which the transition now changes to PLON, so semantic_state_passed is false even though every other semantic field matches.
* Limits: no full gate, push or judge-manifest edit. The display event-model body, the other jump-table entries and the nonzero event-move callee stay named seams.
* Next: recover the Gamma display event-animation model so the frame-1334 common tail passes.

### 2026-11-30 — Gamma display event-action branch (J/S, no gate)

* Outcome: E102Display's non-empty event-action branch now draws. The private-asset CharacterSelect frontier moves from native_gamma_display_event_animation to native_big_unrecovered_mode, still exit 1 at frame 1334 with screenshot c86ac042; Big now reaches MD_BIG_PLON 14 and Gamma status clears.
* Source: 0x480045 reads eventwk.action.list; null takes the ordinary renderer (0x4800aa, callback 47f990 plus table or generated action), non-null runs 47ef40 then 417fb0(primary,4). The reached PLON node has link_frames 0, so 47ef40 returns without blending and 417fb0 takes the single-action path.
* Changed: display() now dispatches the ordinary renderer only on an empty list; event_model selects the event texture list, palette 4, draws the event object and motion through the shared animated-model owner, advances the event timer by loop count times speed with the source odd-mode wrap, resets palette 0, then draws the shared arm. The arm moved into draw_display_arm used by both bodies. The logic increment is borrowed from the session frame mode.
* Verified: make -j10 build/sadx-native exits 0. native-gamma-display exits 0 at 106 draws and 3060 vertices for the stand path, with 108 PLON event draws and the event timer advancing 0 to 1. gamma-common-tail-binding exits 0. Readability, layers and profile patches exit 0; provenance reports only the inherited amy-rose inventory gap and the guest 0x3b22dc0/1 overlap.
* Limits: no full gate, push or judge-manifest edit. EPJoinVertexes welding and the late_ActionEx queued DrawModelEx entry are not recovered; the event pose uses the immediate shared animated-model renderer. The blend helper, follow-up node and one-shot completion stay named stops.
* Next: recover Big MD_BIG_PLON 14, the new frame-1334 stop.

### 2026-11-30 — Big MD_BIG_PLON body and mode-14 action update (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_big_unrecovered_mode to native_amy_check_next_action_submode, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; Big's frame-1334 exec now completes and no CharacterSelect frame is presented.
* Mapping: BigTheCat 0x490a00 dispatches at 0x490b30 by indexing the signed mode through the jump table at 0x49143c and capping at 0x3a; entry 14 is 0x491256, the shared common tail (PSetMotion 0x44a800 first), so MD_BIG_PLON has no ground-sequence body. BigUpdateActionState 0x48e640 dispatches mode minus one at 0x48e732 through 0x4908b4; mode 14 is 0x48f094, which tests task status 0x800 and either takes the holding transition 0x48d7c0 or falls to 0x48f67a (BigCheckNextAction only).
* Changed: Mode gains Plon, run() routes mode 14 through the common tail, and the action update runs the reached next-action check with the holding branch a named stop.
* Import: none; request zero reuses the imported Stand action.
* Verified: make -j10 build/sadx-native rc 0. native-big-assets, native-big-display (55 draws, 2947 vertices; new mode-14 common-tail pass), big-child-b-chain, player-underwater and character-shadow rc 0. Readability, layers and profile patches rc 0; provenance rc 1 with only the inherited amy-rose inventory gap and guest 0x3b22dc0/1 overlap.
* Frontier: build/big-plon-frontier/result.json is exit 1, frame 1334, stop native_amy_check_next_action_submode, screenshot c86ac042, semantic state passed.
* Limits: no full gate, push or judge edit. The held-PLON transition and every other Big mode stay named seams. Amy's sub-mode stop is the next frame boundary.
* Next: recover AmyCheckNextAction's sub-mode body.

### 2026-11-30 — Amy next-action sub-mode and MD_AMY_PLON dispatch (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_amy_check_next_action_submode to native_amy_display_event_model, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; no CharacterSelect frame is presented.
* Mapping: AmyCheckNextAction 0x487810 reads the signed task byte +1, rejects anything outside 1..50, then maps the 50-byte table at 0x487c34 into the 24-entry jump table at 0x487bd4. The preview stores sub-mode 12, selecting entry 7 at 0x487918.
* Changed: the reached entry stores MD_AMY_PLON 0x0d and request zero, clears the task pitch/roll and both speed owners, and takes the tail at 0x487a6e (clears the 0x500 pair when 0x100 is set, then 0x2000). The shared no-op entry returns zero; other entries stay seams.
* Dispatch: AmyRose 0x48abf0 dispatches at 0x48aca0 through 0x48b5b8; entry 0x0d is the shared common tail 0x48b4f0, so MD_AMY_PLON has no ground body. run() now routes mode 13 to the common tail.
* Verified: make -j10 build/sadx-native exits 0. native-amy-assets (80 declarations), player-underwater and character-shadow exit 0. Readability, layers and profile patches exit 0; provenance exits 1 with only the inherited amy-rose inventory gap and guest 0x3b22dc0/1 overlap.
* Frontier: build/amy-next-action-frontier/result.json is exit 1, frame 1334, stop native_amy_display_event_model, screenshot c86ac042, semantic state passed; Amy is mode 13, Big and Gamma are mode 14. The harness pins the older title hash c7d02f64, so the image assertion does not pass.
* Limits: no full gate, push or judge edit. AmyDisplay's event-model branch (the new stop), every other sub-mode and the next-tick mode-13 action update stay named seams. Request zero reuses the imported Stand action.
* Next: recover Amy's display event-model branch.

### 2026-11-30 — Shared DrawEventModel body and Amy PLON display (J/S, no gate)

* Outcome: the CharacterSelect frontier moves from native_amy_display_event_model to native_knuckles_unrecovered_mode, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; no CharacterSelect frame is presented.
* Mapping: DrawEventModel 0x4187d0 loads PaletteLightType (0x90c4e8, data initialiser two, no source write) and calls 0x417fb0 with it; E102Display calls 0x417fb0 directly with light four. The body returns on MissedFrames (0x3b1117c), reads the event work action head and its motion frame count, selects the node texture list and light, submits the node action at the event timer (late_ActionEx for mode bits 4 and 8 clear), advances the timer by gu32loop_count times speed, resets the light and stores the timer.
* Changed: a new shared player/event_model module owns the recovered body behind a Services seam; event_actions gains the event timer accessors. Amy's binding supplies its motion resources and the animated-model renderer, so its display seam is no longer a STUB. Big, Miles, Knuckles and Sonic keep their own event-model seams because their contexts differ; their comments now name the shared owner.
* Reached Amy state: node mode one (loop), link frames zero, speed 0.25 and no successor, so the timer wraps by subtracting the ten-frame action length. Gamma's event branch is the same submission shape with light four and can later route through the shared body.
* Verified: make -j10 build/sadx-native exits 0. The new event-model unit exits 0 (call order, missed-frame suppression, negative and 0x20 light suppression, timer wrap, blend/one-shot/next stops). native-amy-assets, native-gamma-display (106 draws, 3060 vertices, 108 PLON event draws), event-actions and native-preview-events exit 0.
* Checks: readability, layers and profile patches exit 0. Provenance exits 1 with only the inherited amy-rose counterpart path and the guest 0x3b22dc0/1 overlap.
* Limits: no full gate, push or judge edit. EPJoinVertexes welding and the queued late_ActionEx entry are not recovered; the reached pose uses the immediate animated-model renderer, as Gamma did. gu32loop_count has no native owner, so the session logic increment supplies the advance factor. The harness still pins the older outgoing title, so only stop, frame, exit and semantic state are observed.
* Next: recover Knuckles' frame-1334 mode stop.

### 2026-11-30 — Knuckles mode-16 dispatch and action update (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_knuckles_unrecovered_mode to native_miles_unrecovered_mode, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; Knuckles is mode 16 and no CharacterSelect frame is presented.
* Mapping: KnucklesTheEchidna 0x47a770 indexes the signed mode through the table at 0x47b508 after the 0x39 cap; entry 16 is 0x47b350, the shared common tail, so MD_KNUCK_PLON has no ground body. Knuckles_Act1 0x478020 case 16 tests status 0x800 and otherwise calls KnucklesCheckNextAction; case 9 re-tests the next-action gate first.
* Changed: the action update gains the mode-9 next-action prefix and the mode-16 re-check; run gains the mode-16 common-tail route. The held-object 0x800 branch stays a named seam.
* Verified: make -j10 build/sadx-native rc 0. native-knuckles-assets (90 declarations), knuckles-child-b, knuckles-heat-attack and knuckles-initialization-effect rc 0. Readability, layers and profile patches rc 0. Provenance rc 1 with only the inherited amy-rose inventory gap and guest 0x3b22dc0/1 overlap. Constexpr tables keeps the same 16 pre-existing drifts as main after refreshing the four Knuckles model-table file hashes.
* Frontier: build/cs-frontier-knuckles-mode16-rebuilt/result.json is exit 1, frame 1334, stop native_miles_unrecovered_mode, screenshot c86ac042 and semantic state passing. The harness pins the older title c7d02f64, so its image assertion fails.
* Limits: no full gate, push or judge-manifest edit. The mode-16 case is not exercised in this frontier because the stop follows Miles first; request zero reuses the Stand action, so no recipe import. The Miles fall next-action prefix is the next item.
* Next: recover the Miles fall next-action prefix so the stop reaches native_miles_check_next_action_submode.

### 2026-11-30 — Miles fall mode-10 case and PROP dispatch (J/S, no gate)

* Outcome: Miles completes his frame-1334 action update and exec. The private-asset CharacterSelect frontier moves from native_miles_unrecovered_mode to sonic_unrecovered_body, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; no CharacterSelect frame is presented.
* Mapping: Tails_Act1 0x45e5d0 dispatches mode minus one through the table at 0x460b30; mode 10 is 0x45ef4b, which runs MilesCheckNextAction, MilesCheckFall and MilesCheckJump before the speed/PCheckBreak re-entry and the shared fall tail. MilesTalesPrower 0x461700 indexes the table at 0x4624cc by mode; mode 61 is the shared common tail 0x4621ec.
* Changed: the action update gains the mode-10 checker chain with the remaining speed/break/tail path a named seam, plus the bodyless mode-61 entry. MilesCheckNextAction now reads taskwk+1 as a signed sub-mode within 1..50; sub-mode 49 stores MD_MILES_PROP and request 0x29, clears the shared fade current at playerwk+0x98, sets status 0x400, and writes task timer bits 0 and 8. run gains the mode-61 common-tail route.
* Verified: make -j10 build/sadx-native rc 0. native-miles-assets keeps 102 draws and 10557 vertices; player-underwater, view-check and character-shadow rc 0. Readability, layers and profile patches rc 0. Provenance rc 1 with only the inherited amy-rose inventory gap, guest 0x3b22dc0/1 overlap and missing native-counterparts file.
* Frontier: build/cs-frontier-miles-mode10-before/result.json is native_miles_unrecovered_mode at frame 1334; build/cs-frontier-miles-mode10-after/result.json is sonic_unrecovered_body at frame 1334. Miles is mode 10 status 4096 before and mode 61 status 1024 after.
* Limits: no full gate, push or judge-manifest edit. Constexpr tables exits 1 on nine changed source-evidence hashes that cover unchanged declarations in the Miles core and binding; this needs a separate evidenced judge refresh. The harness pins the older title c7d02f64, so its image assertion fails. fall_continuation and every other next-action sub-mode stay named seams.
* Next: recover Sonic's frame-1334 mode-12 body at the new stop.

### 2026-11-30 — Sonic fall mode-12 action case and PLON sub-mode (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from sonic_unrecovered_body to native_miles_jiggle_animation_action, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; no CharacterSelect frame is presented.
* Mapping: Sonic_Act1 0x496f50 dispatches mode minus one through the table at 0x49a850; mode 12 is 0x4979af. Its first check, SonicCheckNextAction 0x495fa0, fires because SetInputP sets status 0x1000 and sub-mode 12; that 50-entry table at 0x4967b4 selects index 11, 0x4960d6.
* Changed: the reached sub-mode stores MD_SONIC_PLON 0x14 and request 0, zeroes the task pitch/roll, clears both speed owners through PClearSpeed 0x43c550, then the shared tail drops the 0x500 pair when 0x100 is set and clears 0x2000. action_checks gains the mode-12 Event and RollRelease verdicts and the grounded guard.
* Verdicts: Event fires and returns, so RollRelease and the grounded guard are not evaluated; the airborne preview never reaches the landing sound, PCheckBreak, idle/stand or walk re-entry, which stay a seam. Sonic idles nowhere, so the idle-animation seam is left named.
* Verified: make -j10 build/sadx-native rc 0. sonic-frame2-native rc 0 now runs three ticks and reports mode 20 for the next-action tick; sonic-model-native, sonic-initialization-native, sonic-animation-integration and sonic-actions rc 0.
* Verified: oracle-sonic-model is partial identical with 80 cases, values matching, zero failures and 34 flag partials. Readability, layers and profile patches rc 0.
* Frontier: build/cs-frontier-sonic12-before/result.json is sonic_unrecovered_body at frame 1334; build/cs-frontier-sonic12-after2/result.json is native_miles_jiggle_animation_action at frame 1334, semantic state passed. Sonic is mode 20 before and after the next stop.
* Limits: no full gate, push or judge-manifest edit. Provenance rc 1 with only the inherited missing amy-rose inventory file and the guest 0x3b22dc0/1 overlap. Other next-action sub-modes, the landed chain and the Miles jiggle action row remain named seams.
* Next: load or recover the Miles jiggle animation action row that now stops the frame.

### 2026-11-30 — Miles prop request import and jiggle tick (J/S/assets, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_miles_jiggle_animation_action to sonic_display_free_word, still exit 1 at frame 1334 with semantic state passing and screenshot c86ac042; no CharacterSelect frame is presented.
* Cause: the frame-1334 state has Miles at MD_MILES_PROP mode 61 and status 1024, so MilesCheckNextAction sub-mode 49 stored request 0x29 (41). The binding tail_source requires the request row loaded, and recipe 41's declaration 20 was outside the imported closures and explicitly unavailable, so this is the missing-recipe case, not a wrong-owner lookup.
* Import: append-only Miles recipe 41 closure (declaration 20, marker 0x50000140, source action 0x1048f9f4, object 0x10437c44 which is MILES_OBJECTS row 1, 68 parts, 16 frames); the canonical prefix stays byte-identical (67144379) and every other row keeps its boundary.
* Changed: tools/import/miles_actor_resources.py records prop_closure and loads declaration 20; no game-tier binding change.
* Verified: make -j10 build/sadx-native rc 0. native-miles-assets rc 0 at 102 draws and 10557 vertices, now proving request 0x29 resolves to jiggle_source_objects[1] while row 49 stays unavailable; miles-jiggle-deformation rc 0; gamma display 106 draws and 3060 vertices, big 55 and 2947, knuckles assets rc 0.
* Verified: oracle-miles-jiggle partial identical, values match with 766 FP flag mismatches. Python gamma actor resources passes all 15 tests. Readability, layers and profile patches rc 0; provenance rc 1 with only the inherited amy-rose inventory gap and guest 0x3b22dc0/1 overlap; constexpr tables rc 1 on the pre-existing kStageCharacterSounds drift.
* Frontier: build/frontier-miles-prop/result.json is exit 1, frame 1334, stop sonic_display_free_word, semantic state passed, screenshot c86ac042; the harness still pins title c7d02f64 so its image assertion fails.
* Limits: no full gate, push or judge edit. The next stop is Sonic's display free-word write, not the guessed Gamma Act case; the jiggle tick is proved only by the frontier moving past it, not by an observed deformation.
* Next: recover Sonic's display free-word clear so the frame-1334 presentation continues.

### 2026-11-30 — Gamma PLON mode-14 action update (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_gamma_unrecovered_mode to native_amy_unrecovered_mode, still exit 1 at frame 1335 with semantic state passing and screenshot ce1568a4; no CharacterSelect frame is presented.
* Mapping: GammaMain 0x483430 indexes the signed mode directly through the table at 0x4841d0; mode 14 is 0x48407b, the shared common tail, so MD_E102_PLON has no ground-sequence body. GammaProcessAction 0x481460 dispatches mode minus one through 0x483344; mode 14 is 0x482177, which tests task status 0x800 and otherwise calls GammaCheckNextAction 0x480870 and returns its result.
* Changed: process_action gains the mode-14 case. The held-object branch stays a named unrecovered seam because it would call the second checker 0x480ba0 with its own sub-mode table; the reached status is clear, so the shared next-action check runs and its result is discarded.
* Verified: make -j10 build/sadx-native rc 0. native-gamma-binding, native-gamma-effects and native-gamma-display rc 0 (106 draws, 3060 vertices and 108 PLON event draws). oracle-gamma-selection-core stays partial: 1422 cases, zero value failures and 498 FP partials, rc 2; the probe stubs process_action, so its boundary is unchanged and no probe edit was needed.
* Checks: readability, layers and profile patches rc 0. Provenance rc 1 with only the inherited amy-rose inventory gap and guest 0x3b22dc0/1 overlap.
* Frontier: build/gamma-plon-frontier/result.json is exit 1, frame 1335, stop native_amy_unrecovered_mode, semantic state passed and screenshot ce1568a4; the harness pins the older title c7d02f64, so its image assertion fails.
* Limits: no full gate, push or judge-manifest edit. Amy's mode-13 action-update case is the next stop; Gamma's mode-14 next-action check runs again each tick and leaves the mode stable.
* Next: recover Amy's mode-13 action-update case at the new stop.

### 2026-11-30 — Amy PLON mode-13 action update (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier moves from native_amy_unrecovered_mode to sonic_unrecovered_body, still exit 1 at frame 1335 with semantic state passing and screenshot ce1568a4; Amy's frame-1335 action update now completes and no CharacterSelect frame is presented.
* Mapping: AmyUpdateActionState 0x488880 dispatches mode minus one through the table at 0x48aafc after the 0x34 cap; mode 13 is 0x489210, which tests task status 0x800 and either calls the held checker 0x487c70 or falls to AmyCheckNextAction 0x487810 and returns its result. The reached status is 0x1000, so only the next-action check runs and clears it.
* Dispatch: AmyRose 0x48abf0 indexes the table at 0x48b5b8 by mode; entry 13 is the shared common tail 0x48b4f0, already routed, so the Act side was not missing.
* Changed: update_action_state gains the mode-13 case with the held-object branch a named seam; the reached clear path runs the shared next-action check and returns without the shared exit. A new kHeldObjectStatus names the 0x800 bit.
* Verified: make -j10 build/sadx-native rc 0. native-amy-assets (80 declarations), player-underwater and character-shadow rc 0. Readability, layers and profile patches rc 0; provenance rc 1 with only the inherited amy-rose inventory gap and guest 0x3b22dc0/1 overlap.
* Frontier: build/amy-mode13-frontier-before/result.json is native_amy_unrecovered_mode at frame 1335; build/amy-mode13-frontier-after2/result.json is sonic_unrecovered_body at frame 1335. Both exit 1 with semantic state passing; Amy is mode 13 status 4096 before and mode 13 status 0 after.
* Limits: no full gate, push or judge-manifest edit. The harness still pins the older title c7d02f64, so its image assertion fails. The held checker 0x487c70, the other action-update modes and Sonic's mode-20 body stay named seams.
* Next: recover Sonic's frame-1335 mode-20 action-update body, the new stop.

### 2026-11-30 — Sonic PLON mode-20 action update and drawn CharacterSelect (J/S, no gate)

* Outcome: the private-asset CharacterSelect frontier now presents the drawn screen. The boundary run moves from exit 1 at frame 1335 with stop sonic_unrecovered_body to exit 0 with no stop; the drawn-goal run passes at frame 1400 with semantic state passing and the reference CharacterSelect content signature matching.
* Mapping: Sonic_Act1 0x496f50 dispatches mode minus one through table 0x49a850; mode 20 is 0x497ff2. It tests playerwk equipment bit Upgrades_SuperSonic 0x8000, then task status 0x800, then calls SonicCheckNextAction 0x495fa0 and returns. The reached status is 0x1000 with sub-mode 12, so 0x4960d6 stores MD_SONIC_PLON 0x14 and the 0x4965b4 tail clears 0x500 and 0x2000 but preserves 0x1000, so the store re-fires each tick. SonicTheHedgehog 0x49a9b0 table 0x49bfbc entry 20 is the shared common tail 0x49be04, already routed.
* Changed: action_checks gains the mode-20 case with its SuperSonic and held-object branches as named seams, and the Mode enumerator PlaceOn becomes Plon (MD_SONIC_PLON). New sites map the equipment read and the two alternative next-action callers.
* Verified: make -j10 build/sadx-native rc 0. sonic-frame2-native rc 0 with a new fourth tick that runs the mode-20 case and keeps mode 20 with request 0; sonic-model-native and sonic-initialization-native rc 0. oracle-sonic-model is partial identical with 80 cases, values matching and 34 partials; no probe edit. Readability, layers and profile patches rc 0.
* Frontier: build/cs-frontier-sonic20-before2/result.json is exit 1, frame 1335, stop sonic_unrecovered_body. build/cs-frontier-sonic20-drawn/result.json is exit 0, frame 1400, no stop, drawn goal and semantic state passing.
* Limits: no full gate, push or judge-manifest edit. Provenance rc 1 with only the inherited event-model symbol-kind error, the amy-rose inventory gap and the guest 0x3b22dc0/1 overlap. The SuperSonic 0x494cd0 and held-object 0x496880 next-action owners stay named seams. The boundary mode still pins the older title c7d02f64, so only the drawn-goal mode passes the image check.
* Next: validate the settled CharacterSelect input and cancel path and the outgoing selection transition.

### 2026-12-01 — Drawn CharacterSelect checkpoint (J, full gate)

* The native CharacterSelect image and semantic state passed at frame 1550 with screenshot SHA-256 `add3a05b49b86cd4`. A repeat produced the same image.
* The draw-suppression fault at frame 1550 preserved the semantic checks and was rejected for a uniformly blank frame.
* The recorded full gate exited 0 with 371 native program invocations and 659 Python tests. The saved log and all 2,659 file hashes matched before publication.
* The boundary-mode run still stops at `native_gamma_unrecovered_mode` at frame 1335. A frame 2500 probe passed semantic state and failed the reference content signature check at 12.4 against the limit of 12.
* Cursor input, cancel and confirmation, a fresh source-only build of this checkpoint, and gameplay remain open.
* Receipts are `drawn-batch-gate.json`, `drawn-batch-judge-evidence.json`, and `draw-suppression-qualification.json` in `reference/production-integration-20261110/`.
