# Independent review — packet/view-check, range `3a221a10..HEAD`

Reviewer: fresh sub-agent (not the author). Read-only review.
Branch: `packet/view-check`, HEAD `10063ff1` (`docs: journal the Knuckles heat attack and effect children`).
Subject: actor children batch — CharBubble, character initialization effect (Sonic/Knuckles/Miles/Amy/Big),
Miles fade tail, effect slot imports, Sonic/Miles jiggle quills and their oracles.

Sources read first: `AGENTS.md`, `docs/STYLE.md` (§1–12, especially §12), `docs/JUDGE.md`,
`docs/HANDOFF.md` (the 2026-11-29 entries).

Method (no `make gate`, no edits, no commits):
`check_provenance.py`, `check_readability.py`, `check_layers.py`, `check_global_owners.py`,
`check_profile_patches.py`, `check_judge.py`, `tools/oracles/verdict.py`, Capstone
disassembly of the original functions from `game/pristine/sonic.exe` (SHA `6b0937ca…`),
PE byte reads of the CharBubble group table, and a full regeneration of the Sonic actor pack
into a temp dir (`reference/python` + `tools/import/sonic_actor_resources.py`).

---

## Load-bearing issue (read this first)

### P1 — The shipped CharBubble rewrite is not judged by the CharBubble oracle; two owners of the same source functions

The range adds a complete new CharBubble module, but an older, still-judged module already
owns the exact same four source functions.

- New (shipped, wired live): `src/player/char_bubble.hpp:76-82` annotates
  `0x4a2b60 CharBubble_Init`, `0x4a2570 CharBubble_Main`, `0x4a0760 CharBubble_Display`,
  `0x4a0720 CharBubble_Delete`. It is wired into the live selection scene at
  `src/runtime/native_selection_preview.cpp:669-700`.
- Pre-existing (still in the gate): `src/player/player_auxiliary_effect.hpp:70-73` declares
  `player_auxiliary_effect_*_callback` for the same four addresses; it is judged by
  `tools/oracles/verify_original_player_auxiliary_effect.py`
  (`tests/probes/native_player_auxiliary_effect_probe.cpp`, `tests/unit/player_auxiliary_effect.cpp`,
  manifest row `tests/unit/manifest.tsv:53`, oracle report frozen in
  `reference/judge-manifest.json:199-200`, `…:1085`, `…:1479`).
- The HANDOFF says "oracle-player-auxiliary-effect stays partial with 43 cases and 5 flag partials"
  (`docs/HANDOFF.md:1514`), but that oracle runs the **old** module's probe. No oracle, probe, or
  differential compares the **new** `char_bubble` against the original, so GOAL §7 step 4's
  "unchanged oracle for a rewrite" is not met for a rewritten, now-shipped system.
- The two implementations also diverge: the old one keeps the real selected group table
  (`src/player/player_auxiliary_effect.cpp:148-176`) so its owner graph can read the actual
  per-group rows; the new one hard-codes the rows (next finding). Two live owners of one
  source function violates the spirit of "one owner per source address" and makes the gate
  report on code that no longer runs.

Fix direction (not applied): retire/migrate `player_auxiliary_effect` and point its probe at
`char_bubble` (or add a probe that runs `char_bubble`), then rerun the unchanged oracle.

---

## P2 findings

### P2 — CharBubble roll threshold is wrong for Amy: 0.4 used where the source table says 0.3

- `src/player/char_bubble.cpp:52-57` hard-codes `variant == 2 ? 0.4f : 0.1f` and the comment
  claims "the only rolling non-zero variant, two, rolls at 0.4".
- The source reads `row + 0x34` from the **selected group** (`4a261d` / `4a266a`:
  `fld dword ptr [row + ecx*8 + 0x34]`, row = `[taskwk+8] + variant*72`). The group table at
  `0x9275a0` (216-byte stride; ids 2,7,0,3,5) has `variant 2` = **0.4f for groups 0–3 but
  0.3f for group 4 (Amy, base `0x927900`, row 2 at `0x9279b4` = `0x3e99999a`)**. Verified by
  reading `game/pristine/sonic.exe`.
- So for Amy swimming (`secondary_mode == 0x27`, state 0) the source rolls at 0.3 and the port
  rolls at 0.4. The unit test locks this in with a Sonic-only fixture
  (`tests/unit/char_bubble.cpp:204-208`, `run()` uses `swimmer(0)`), so Amy is never exercised.
- Current blast radius is bounded because `try_spawn` is still a seam (`char_bubble.cpp:66-73`
  throws `Boundary::BubbleSpawn` once the shadow bit is set), so today this only changes
  *whether the stop is reached* for some rand draws. It becomes a P1 the moment the bubble
  spawn body is recovered. The same wrong fact is journaled at `docs/HANDOFF.md:1512`.

### P2 — `SubAngle` / `AdjustAngle` are re-implemented many times, with opposite argument conventions

The source has one `SubAngle` (0x4383a0) and one `AdjustAngle` (0x438350). This batch adds more copies:

- `src/player/player_heading.cpp:36` `sadx::sub_angle` (new; header `src/player/player_heading.hpp:11-13`
  even says "same source function as animation_engine's animation_angle_delta"), used by Amy/Big.
- `src/player/knuckles_selection_core.cpp:569-585` `direct_ahead_sub_angle` + `direct_ahead_adjust_angle` (new).
- `src/player/miles_selection_core.cpp:647-664` `auxiliary_sub_angle` + `auxiliary_adjust_angle` (new).
- Pre-existing owners: `src/player/animation/animation_engine.hpp:786` (`// FUNCTION: SONIC 0x4383a0 SubAngle`)
  and `src/player/player_heading.hpp:16` (`adjust_angle`, 0x438350); `src/player/sonic_model.cpp:29` `sub_angle`.

The conventions are not uniform: `animation_angle_delta(a,b)` computes `b - a`
(`animation_engine.hpp:787`), while `sub_angle(a,b)` computes `a - b`. Duplicating a shared
source body with a flipped sign convention is a correctness trap and violates STYLE §4
(shared body → one named function) and the review checklist item 9 (no structure the original
lacks). Knuckles/Miles add two new copies in this range instead of calling the existing owner.

### P2 — Miles tail line/plane intersection re-implements `LinePlaneParallel` in the runtime binding, with different precision and a different NaN branch

- `src/runtime/native_miles_binding.cpp:629-656` implements its own `line_plane`: plain-float
  `dot` with association `x*x + y*y + z*z`, `std::sqrt`, and `if (std::fabs(cosine) < 0.025f)`.
- The existing exact owner `LinePlaneParallel` (0x795770) is
  `src/player/big_selection_core.cpp:382-406`; it uses `fidelity::ExactFloat`, source-order
  `zz+yy+xx`, and **treats unordered as parallel**
  (`return less || unordered`, line 405). For `NaN`/`0/0` inputs the Miles binding takes the
  non-parallel branch while the source/existing owner takes the parallel branch.
- This is both a duplicated shared body and a different arithmetic tier inside a runtime
  adapter, which ADR-0008 §5 explicitly says is not readability progress.

### P2 — `char_bubble::PlayerFacts` puts "the fixture did not supply this" optionals in the game tier

- `src/player/char_bubble.hpp:26-32`: `secondary_mode`, `animation_frame`,
  `shadow_prior_attributes_top` are `std::optional`, with the comment "A missing optional fact
  stops at its source instruction".
- STYLE §6 and ADR-0007: `std::optional` in the game tier means "absent in the game", never
  "the fixture did not supply it"; that belongs in the adapter. The binding
  (`src/runtime/native_selection_preview.cpp:620-627`) fills them from similarly optional
  native state, so the game-tier module is built around fixture gaps.

---

## P3 findings

### P3 — Zero-key morph guard tests the count, the comment (and the source) test the pointer

`tools/import/character_actions.py:243-249`:

```python
# The source face walk 0x4404d0 skips a node whose MDATA2 key
# pointer is null ...
if not shapes:
    result.extend(struct.pack("<IIII", 0, 0, 0, 0))
```

The source at `0x4404ef` tests the **first pointer** of the 16-byte MDATA2 entry
(`mov eax,[eax]; test eax,eax; je 0x44051a`), not the count (`shapes`). The walk at
`0x4404d0` also never consults the per-node counts. A count==0 / pointer!=0 (or a normal-only)
entry would be silently zeroed even though the source would not skip it. Not observed in the
current packs, but the justification is not the instruction the comment cites.

### P3 — `FUN_<hex>` name in a game-tier annotation

`src/player/miles_selection_core.cpp:452`: `// FUNCTION: SONIC 0x45d9d0 FUN_0045d9d0`.
AGENTS says never put a `FUN_<hex>` name into `src/`; the symbol DB only has the Ghidra
placeholder, so this should use a descriptive name (or an `overrides.tsv` entry).

### P3 — "shared installer every character initialization effect uses" is not what the code does

`src/player/character_initialization_effect.hpp:74-77` calls `initialize()` the shared installer,
but Sonic (`src/player/sonic_model.cpp:506-531`), Knuckles
(`src/player/knuckles_selection_core.cpp:717-744`) and Miles
(`src/player/miles_selection_core.cpp:1030-1060`) each re-implement the same allocation inline;
only Amy/Big call the helper. Either the helper is shared or the distinct source installers stay
distinct — the file does both.

### P3 — Miles importer provenance limits contradict each other

`tools/import/miles_actor_resources.py:258-261` lists both
"Interpolation rows 14/15 and fade rows 16/17 are imported; …" and
"Interpolation rows 14/15 are imported; the fade-driven rows 16/17 stay an explicit boundary."
One of the two is stale (16/17 are now imported).

### P3 — Dead / untraced `Work.player_index`

`src/player/char_bubble.hpp:23` and `src/player/char_bubble.cpp:105` store the player index in
the typed work, but nothing reads it: `update` re-reads `primary_work + 0x34`
(`char_bubble.cpp:114-121`), as the source does. The source `initialize` does not read that word
either (PInitialize stores it), so the extra read/store in `initialize` is over-modelling.

### P3 — Batch is not gate-green and has no committed verification artifacts

`python3 tools/gate/check_judge.py` reports 25 violations (unmanifested new oracle probes,
mutant fixtures, unit tests; changed `constexpr-table-review.json`, `manifest.tsv`, probes).
There is no `reference/production-integration-20261129*` directory; the HANDOFF frontier stops
("frame 1332, stop …", "102 draws/10557 vertices") and the "all 8 mutants caught" line have no
committed run artifact. The entries honestly say "no gate", so this is expected for a packet in
progress, but the packet cannot be judged complete as-is.

---

## Explicit "no finding" areas (checked, no issue found)

- **Heat attack (0x474070 / 0x473fe0)**: disassembled and compared. The `playertwp` destroy
  guard, phase-byte increment order, `timer <= 0`, `timer >= 0x78` with exact-clamp aura,
  particle mask 3, particle alpha `timer * 0.008333334f`, aura angle `phase << 10`, and alpha
  `(sin + 1.0) * 0.5` all match (the float order is equivalent because the m32 constants force
  no extra intermediate rounding that survives the final binary32 store). The unit test's
  clamp/`0xffff`/absent-player cases match the source. No finding.
- **CharacterInitializationEffect executor/destructor (0x440560 / 0x440540)**: disassembled and
  compared. Switch dispatch (signed byte, `>4` default), case-0 store order, table/row reset,
  `frame += speed`, clamp on `>1.0` (NaN skips), completion on `>=1.0`, `table_point++`,
  sibling-original vs sibling-morphed ordering, and the destructor's sibling/table clears all
  match. (`frame/frame_count` is plain-float division vs x87 extended-then-store; a
  theoretical 1-ulp double-round on an unmapped path — not reported as a finding.)
- **CharBubble init/update/display/delete control flow**: disassembled `0x4a2ae0`, `0x4a2570`,
  `0x4a04c0`, `0x4a0760`, `0x4a0720`. Callback store order, `taskwk+0x10/+1/+6` clears,
  `GetCharacterID(0)` scan order and group mapping (2,7,0,3,5), variant from
  `secondary_mode == 0x27`, the null-row `variant==0` free, the wait decrement/wrap to
  `0xffff`, the animation-frame `<= 1.0` trigger (NaN skips), the MissedFrames gates, and the
  `set_blend(0,8)/(1,10)` order are faithful. The two CharBubble defects above are the
  exceptions.
- **Jiggle oracles (`sonic_jiggle`, `miles_jiggle`)**: holdout cohort is generated from
  `seed ^ 0x5a5a5a5a` without the curated cases — real separation. All seven/eight mutant
  patterns exist verbatim in `advance_jiggle` and touch values on exercised paths. Both reports
  are `passed:false` with `values_match:true` and 887/766 precision-flag mismatches, and the
  HANDOFF reports them as partial. `make oracles-verdict` prints `partial` for both. Honest.
- **Importer append-only/prefix**: regenerated the Sonic-only pack into
  `/tmp/sonic-import-check` (`3545` records, `947128` bytes, `cbb6c208…`). Compared against the
  committed canonical pack (`3571`, `953072`, `67144379…`): **only byte offset 8 (the record
  count word) differs; everything from offset 368 to the end of the Sonic pack is
  byte-identical.** Append-only holds.
- **Static gates**: provenance 0 errors; readability 0 regressions; layers 0 violations;
  global owners 0 duplicate bytes; profile patches 0 undetermined. No new address-shaped code,
  `*_at_<hex>`, or EXE constants in the new game-tier bodies.
- **No-op guards**: the CharBubble `0x4f88a0` claim ("bare zero return") is correct
  (`xor eax,eax; ret`); `0x4a04c0`'s shadow-bit-1 early return is correct (`test al,2`).
- **Pack count/handle updates** in `selection_character_pack.cpp`, `native_character_selection_assets.mm`,
  `gamma_asset_pack_check.cpp`, `selection_pack_append.mm` are backed by the prefix digests and
  the regeneration above; no masking of an altered prefix.

---

## Summary

| Severity | Count | Items |
|---|---|---|
| P1 | 1 | CharBubble rewrite unjudged + duplicate owner of 0x4a2b60/0x4a2570/0x4a0760/0x4a0720 (old oracle still on the dead module) |
| P2 | 4 | Amy roll threshold 0.4 vs 0.3; SubAngle/AdjustAngle duplicated with flipped conventions; Miles `line_plane` plain-float duplicate of `LinePlaneParallel` with different NaN branch; `PlayerFacts` optionals in the game tier |
| P3 | 6 | importer zero-key count-vs-pointer claim; `FUN_0045d9d0` in src; "shared installer" overstatement; contradictory Miles import limits; dead `Work.player_index`; no gate/no committed evidence |

Highest-priority fixes: (1) make the CharBubble oracle judge `char_bubble` and retire the
duplicate, (2) make the roll threshold read the real per-group row (Amy = 0.3), (3) collapse the
SubAngle/AdjustAngle copies onto one owner, (4) move the Miles line/plane math to the existing
exact owner.
