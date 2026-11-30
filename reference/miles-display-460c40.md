# MilesDisplay recovery note

Subject: `sonic.exe` sha256 `6b0937ca…24cd74`. Symbol `MilesDisplay` at SONIC
`0x460c40` (`SADXFunctionsNew.h`, `TaskFunc`); the classic header names the same
entry `Tails_Display`. Ghidra evidence
`ev_472a72035b950ce2d0a8b8205233ca1302aad99e38f41a3e4e2155e0004af66e`, body
`0x460c40..0x461440`.

The Ghidra body is split at `0x460cc0`: `0x403070` is an `njSetTexture` wrapper
that ends in `jmp 0x77f3d0`, and Ghidra treats the call as non-returning. The
live middle `0x460cc1..0x461415` is therefore absent from the decompiler result.
The complete instruction stream is retained in
`miles-display-460c40.disasm.txt`; `0x460c40..0x461440` is the real extent.

Recovered path for the CharacterSelect Miles Stand actor:

1. `dsCheckViewV(taskwk+0x20, 10.0f)`.
2. Palette 2; the `taskwk+0xf` bit 2 branch resets the free-work display pair.
3. The `taskwk+6` bit 1 (0x200) branch skips the body to the palette-0/shadow
   epilogue.
4. `njSetTexture(texlist_miles)`; save control 3D; constant attribute 16;
   white material; push the current frame.
5. Body placement from `center_height`; the unit frame rotates Z, X, and the
   negated Y, adds the task position, stores collision record 0 center, then
   rotates Z, X and the half-turn-minus-Y facing.
6. Animation selection: `+0x120 == 2` uses the generated action; otherwise the
   source `PL_ACTION` row selected by `+0x124`/`+0x126`, drawn at `+0x130`.
7. The table action is submitted through `ds_ActionClipNoScale` (`0x407020`),
   bound to `animated_model::action_clip_no_scale` with the imported MILES
   action/motion and the Stand request zero.

The first animation-14 body transform is implemented. Event models, generated
actions and the timer-driven animation override remain named seams. The source
then runs the tails interpolation over `MILES_OBJECTS` rows 14/15 and, on the
fade-driven branch, rows 16/17, each drawn through the shared two-step loop.
After those draws the fade tail (`0x45d9d0`) advances `TailsMorphCounterThing`,
morphs `MILES_MODELS` rows 9/10 from row 13, and the post-fade tail ramps the
display target and blends rows 9/10 and 7/8/11/12. The vertex morph
(`0x45ad40`), meshset refresh (`0x4389d0`), vertex normals (`0x4390f0`) and the
shared `MorphPoints` (`0x439f20`, also used by `Sonic_MorphStretchyFeet`) are
unrecovered shared engine primitives and stay named seams, so the integrated
normal path stops at `native_miles_morph_tail_vertices`; the fade-driven draw
(`0x45ac40`) stays `native_miles_display_fade`.

Observed source float constants on the reached path: `0x7dcc98` = 0.5f (body
center), `0x7dcb10` = 1.0f, `0x7dcb2c` = 0.0f, `0x7dd554` = 0.01f,
`0x7e05d8` = 0.33333334f, `0x7dce5c` = 0.8f, `0x7e0170` = 4096.0f,
`0x7e0848` = -32768.0f, `0x7df198` = 1.6666666f, `0x7e084c` = 8192.0f.

The native unit `native-miles-assets` drives the real
`TitleScene::exec_selection_miles` callback and observes 34 draws / 3519
vertices before the tails seam. The private-asset frontier is unchanged:
frame 1332, title `c7d02f64…`, stop `sonic_display`.
