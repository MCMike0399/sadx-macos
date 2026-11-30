# packet/sonic-effect-slots

Scope: the Sonic initialization effect's imported object and motion closure, and the
shared CharacterInitializationEffect executor.

## Recovered / imported

* SONIC_OBJECTS slots 45, 46 and 47 (the face work's sibling, original and morphed
  buffers) and SONIC_MOTIONS[0] (NJD_MTYPE_VERT_4|NORM_5, MDATA2 vertex/normal shape
  motion). Appended after every existing declaration in
  `tools/import/sonic_actor_resources.py`; earlier record identities, the Sonic Stand
  action, the slot 55 aura tree and the 2949-record prefix digest
  `58541b2d3367502c2221269512eed05d5c894eea99003334315ccc188433d045` are unchanged.
* The pack schema gains selection-only `MorphTracks` (16) and `MorphKeys` (17) records
  for NJS_MKEY_P face-shape keys; the loader validates the motion, track and key graph.
* `CharacterInitializationEffectExecutor` (SONIC 0x440560) and its destructor
  (0x440540) now live in the shared `src/player/character_initialization_effect.*`
  game-tier owner, not in Sonic-specific code. The 32-byte work is typed from the
  source `PL_FACE` layout.
* Evidence: `ev_5064eca3934e0307320a5735b8fc8f110ccfd86f57d1d169fd6d3987f4b9ffc7`
  (capstone bodies 0x440540, 0x440560, 0x418860, 0x4404d0). 0x440560 and 0x4404d0 are
  named in `reference/symbols/overrides.tsv`.

## Limits

* The effect's reached Sonic path (mode zero, then idle event face) is implemented and
  unit-driven. The event face update (0x418860), the character FACETBL row read, and
  the face morph tree walk plus its `BigMorphVertices` blend (0x4404d0/0x4385b0) are
  named seams; the connected preview does not reach them.
* The executor does not issue a draw call. It swaps the sibling object link
  (`sibling`, `original`, `morphed`) that the existing scene display observes; the
  requester's "draw submits" wording is superseded by the actual assembly.
* The source stores the PL_FACE pointer into playerwk+0x70; the native build stores
  the typed owner pointer because no reader is recovered yet.
* No oracle covers 0x440560: it is task/player/scene service composition, not pure
  animation math. The `sonic_jiggle` oracle remains the unchanged partial baseline
  (values match, 887 FP flag mismatches).

## Integration check

* `sonic-initialization-native` drives the installer, destructor, absent-player free,
  mode zero/one idle progression, the table-driven frame advance, and the event-face
  mode four transition.
* `selection-character-pack`, `native-character-selection-assets`,
  `selection-pack-append`, the actor asset/display units and the asset Python tests
  pass against the regenerated canonical and private packs.
* The private-asset CharacterSelect frontier still exits 1 at frame 1332 on the title
  hash, stop `native_player_auxiliary_initializer`.
