# packet/face-morph-chain

Scope: the shared CharacterInitializationEffect face chain — event face update,
FACETBL rows, face morph walk and the vertex blend.

## Recovered

* `player/event_face` — `UpdateEventFace` SONIC 0x418860, `GetFaceNumber`
  0x418730 and `SetFaceTable` 0x4187f0. The source facewk is typed at the source
  offsets (`old`, `__new`, `nbFrame`, `frame`, `dataPtr`, `tablePtr`); the two
  pointers become native `{identity, offset}` cursors so a zero value is the
  source null pointer.
* `player/face_morph` — `MorphFaceObjects` SONIC 0x4404d0 (pre-order object walk,
  one MDATA2 part per node, NJS_MKEY_P old/new key arrays) and
  `BigMorphVertices` SONIC 0x4385b0 (`(1 - amount) * old + amount * new`, exact
  x87 order through `fidelity::ExactFloat`).
* `player/face_table` — the shared FACETBL pointer array at SONIC 0x91d010,
  emitted as 31 typed sequences. Each sequence keeps its terminating zero row.
* The five actor effect adapters (Sonic, Miles, Amy, Big, Knuckles) now run
  executor modes 1..4 through these bodies. The event face-name strings
  `EV_SetFace` installs are not imported; the native reader reports an absent
  name, which is the source null-dataPtr path.

## Evidence

* `ev_5064eca3934e0307320a5735b8fc8f110ccfd86f57d1d169fd6d3987f4b9ffc7`
  (capstone bodies 0x440540, 0x440560, 0x418860, 0x4404d0).
* The 0x4385b0 body was disassembled from the pinned `sonic.exe`
  (`6b0937ca…24cd74`): `fld 1.0; fsub t; fstp m32`, then per component
  `t*new + u*old` with `fmul m32`, `faddp`, `fstp m32`.
* 0x418730/0x4187f0 are named in `reference/symbols/overrides.tsv`; 0x91d010 is
  the `FACETBL_Table` data symbol.

## Verification

* `make -j10 build/sadx-native` exits 0.
* `knuckles-initialization-effect`, `native-amy-assets`, `native-big-assets`,
  `native-miles-assets`, `sonic-initialization-native`, `event-face` exit 0.
* `oracle-big-morph-vertices` is **partial**, not pass: 715 development and 200
  holdout cases have zero value mismatches; only x87 precision flags differ
  (638). All five mutants are caught.
* Frontier: exit 1, frame 1332, stop `native_knuckles_child_b`, title hash
  `c7d02f64`, semantic state passed (unchanged).
* Provenance, readability, layers, profile patches, constexpr tables, global
  owners and repository hygiene exit 0.

## Limits

* The connected frontier does not reach the effect, so the walk is proven by the
  units and the blend by the oracle, not by a connected CharacterSelect frame.
* The face-name string importer and `EV_SetFace` remain unrecovered. The neutral
  table and its 0.75/0.25 random fallback are implemented over the pinned CRT
  rand, but no producer sets a name cursor yet.
* The Big `morph_vertices` seam (0x48c0c0 caller) and the Miles 0x439f20/0x4390f0
  morph primitives are distinct source functions and were not merged.
