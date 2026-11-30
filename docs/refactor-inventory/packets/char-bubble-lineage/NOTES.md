# CharBubble source-lineage packet

Inactive schema-2 ledger / schema-3 receipt generation for the three baseline
members retired by the table-driven CharBubble unification. This packet does not
activate lineage, close behavior debt, refresh conformance, or replace Root
review and the coherent integration gate.

## Retired baseline members and replacements

| Baseline member (commit `f6c4e538`) | Replacement(s) |
| --- | --- |
| `src/player/player_auxiliary_effect.hpp` | `src/player/char_bubble.hpp`, `src/player/char_bubble_table.hpp` |
| `src/player/player_auxiliary_effect.cpp` | `src/player/char_bubble.cpp`, `src/player/char_bubble_table.cpp` |
| `tests/unit/player_auxiliary_effect.cpp` | `tests/unit/char_bubble.cpp` |

The header and implementation are split across the named game-tier CharBubble
owner and the typed table module. The unit test is rewritten against the named
`Services` seam. All replacement snapshots are anchored at first-parent commits
`ee7b9bbb` (owner, test) and `a8477259` (table); each snapshot's content equals
the current live file, so no `integrated` import anchor is required.

## Prior state

Each `prior-member-*.json` record is built from the frozen inventory metadata at
`38b531e5` (whose file hashes already equal the receipt's `baseline_members`).
`prior-inventory-record-*.json` preserves the exact prior record that lists the
retired member's consumers and judge candidates. Both keep the prior
`open_review` disposition and its refusal of semantic/conformance credit.

## Behavior evidence and limits

`behavior-oracle-player_auxiliary_effect.json.txt` is the recorded
`player_auxiliary_effect` oracle summary. It is a **partial** summary, not a
full emulator pass; `behavior-probe-native_player_auxiliary_effect.cpp.txt` is
the updated probe content at the freeze. Neither is rerun by this packet, and
neither grants conformance or replaces Root qualification.

## Inventory rebind recorded with this packet

The same CharBubble series also changed two `already_conforming` files and a
STUB binding's evidence file without refreshing the inventory:

- `src/engine/task.hpp` / `src/engine/task.cpp`: `ee7b9bbb` removed the
  `auxiliary_effect_work` field and its two graph copy lines (the retired type is
  replaced by `char_bubble::Work`). `reviewed_source_sha256`, the self evidence
  hashes, and the `src/engine/task` module `reviewed_members` are rebound to the
  new hashes with a bounded `classification_limits` note; no accepted judge or
  limit was removed.
- `src/runtime/native_title_scene.hpp`: `5db76777` replaced the CharBubble
  `// STUB` annotation with a NOTSA boundary note. The save-warning STUB binding
  evidence hash is refreshed; the binding subject (`create_save_warning` /
  `close_save_warning`) is unchanged and still `unrecovered_open_debt`.

This packet does not edit the generator, the judge manifest, or any game source.
