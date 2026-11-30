"""Append the reached Big mode-zero and fall asset closures to sonic-selection.actions.

Reads only user-owned, hash-pinned source images. No original code is executed.
Existing record IDs and bindings are unchanged; Big declarations whose payload
is outside the reached request-0 and fall request-0e closures keep explicit
unavailable boundaries.
"""
import copy
import struct

from gamma_actor_resources import pack_bytes
from sonic_actor_resources import bss, digest
from character_actions import export
from character_actions import export
from big_declarations import (ACTION_SLOT, CONSTRUCTED_ADDRESS, DECLARATIONS,
                              OBJECT_SLOT, recipes, weld)

CONSTRUCTOR = 0x7d2310
CONSTRUCTED_MOTION = 0x9c08d0
COLLISION_ADDRESS = 0x91c920
COLLISION_BYTES = 144
# Static initializer 0x7ce820 copies these three rows for the direct-ahead task.
DIRECT_AHEAD_ROWS = (22, 23, 24)
DIRECT_AHEAD_INITIALIZER = 0x7ce820
# BigChildTaskA copies BIG_OBJECTS rows 26/27/28 and BIG_MOTIONS row 0 into the
# shared face work; BigChildTaskB swaps BIG_MODELS rows 1/0 on BIG_OBJECTS 27.
EFFECT_ROWS = (26, 27, 28)
EFFECT_MOTION_ROW = 0
SWAP_OBJECT_ROW = 27
SWAP_MODEL_ROWS = (0, 1)
# The fall transition stores MD_BIG_FALL and request 0x0e (14). Recipe and
# declaration indices are different spaces; big_declarations.recipes proves the
# mapping from the sentinel fold of InitBigAnimData.
FALL_RECIPE = 14


def constructed_action(exe, dll, sources, object_table):
    code = (b'\xa1' + struct.pack('<I', OBJECT_SLOT) + b'\x8b\x08\x89\x0d' +
            struct.pack('<I', CONSTRUCTED_ADDRESS) + b'\xc7\x05' +
            struct.pack('<II', CONSTRUCTED_ADDRESS + 4, CONSTRUCTED_MOTION) + b'\xc3')
    if exe.read(CONSTRUCTOR, len(code)) != code:
        raise ValueError('Big constructed action initializer byte proof changed at 0x7d2310')
    root = dll.unpack('<I', object_table)[0]
    logical = struct.pack('<II', root, CONSTRUCTED_MOTION)
    sources.derived[CONSTRUCTED_ADDRESS] = logical
    proof = {'character': 7, 'ordinal': 'recipe96', 'model_export': '___BIG_OBJECTS',
             'model_index': 0, 'constructor_address': hex(CONSTRUCTOR),
             'constructor_bytes': code.hex(), 'constructor_sha256': digest(code),
             'destination_provenance': hex(CONSTRUCTED_ADDRESS),
             'model_provenance': hex(root), 'motion_provenance': hex(CONSTRUCTED_MOTION),
             'initialized_action_words': logical.hex(),
             'initial_zero_fill': bss(exe, CONSTRUCTED_ADDRESS, 8),
             'origin': 'statically reconstructed initializer; not original BSS payload bytes'}
    sources.constructions.append(proof)
    return proof


def append_big(dll, exe, importer, actions):
    importer.verify_round_trip()
    old_records = list(importer.records)
    old_bindings = list(actions)
    old_evidence = copy.deepcopy(importer.evidence)
    old_bytes = pack_bytes(importer, actions)
    sources = importer.image
    object_table = export(dll, '___BIG_OBJECTS')
    action_table = export(dll, '___BIG_ACTIONS')
    declarations = list(dll.unpack('<%dI' % DECLARATIONS, action_table))
    rows, recipe_raw, recipe_proof = recipes(exe, action_table, declarations)
    construction = constructed_action(exe, dll, sources, object_table)
    if [r['row'] for r in rows if r['declaration'] == 'constructed'] != [96]:
        raise ValueError('Big constructed recipe identity changed')
    stand_declaration = rows[0]['declaration']
    if not isinstance(stand_declaration, int):
        raise ValueError('Big request0 recipe has no declaration')
    stand_object, stand_motion = dll.unpack('<II', declarations[stand_declaration])
    _, stand_frames, stand_channels, stand_interpolation = dll.unpack('<IIHH', stand_motion)
    stand_count = importer.animated_objects(stand_object)
    initial = importer.action(declarations[stand_declaration])
    object_declarations = list(dll.unpack('<46I', object_table))
    weld_raw, weld_proof = weld(exe, object_table, object_declarations)
    joins = []
    for index in range(17):
        obj, src, dst, vertices, mode, srcnode, dstnode, original, pairs = \
            struct.unpack_from('<IIIBbBBII', weld_raw, 24 * index)
        if any((srcnode, dstnode, original)):
            raise ValueError(f'unsupported Big weld resource at row {index}')
        entry = {'object': importer.object(obj) if obj else 0,
                 'source_object': importer.object(src) if src else 0,
                 'destination_object': importer.object(dst) if dst else 0,
                 'vertex_count': vertices, 'input_mode': mode,
                 'source_node': srcnode, 'destination_node': dstnode,
                 'original_vertices': 0,
                 'vertex_pairs': importer.array('indices', pairs, 2 * vertices, 2) if pairs else 0}
        inverse = struct.pack('<IIIBbBBII',
            *[importer.source_addresses[entry[k]] if entry[k] else 0
              for k in ('object', 'source_object', 'destination_object')],
            vertices, mode, srcnode, dstnode, original,
            importer.source_addresses[entry['vertex_pairs']] if entry['vertex_pairs'] else 0)
        if inverse != weld_raw[24 * index:24 * (index + 1)]:
            raise ValueError('Big weld inverse proof failed')
        joins.append(entry)
    # Equipment tail identities: BIG_OBJECTS rows 31..36 and BIG_MODELS rows
    # 2..3 are the only table entries the common tail reads.
    objects_table = export(dll, '___BIG_OBJECTS')
    models_table = export(dll, '___BIG_MODELS')
    equipment_objects = [{'index': index,
                          'object': importer.object(dll.unpack('<I', objects_table + 4 * index)[0])}
                         for index in range(31, 37)]
    equipment_models = [{'index': index,
                         'model': importer.model(dll.unpack('<I', models_table + 4 * index)[0])}
                        for index in range(2, 4)]
    direct_initializer = (b'\xa1' + struct.pack('<I', 0x38f6e98) +
                          b'\x8b\x48\x58\x89\x0d' + struct.pack('<I', 0x3c554f4) +
                          b'\x8b\x50\x5c\x89\x15' + struct.pack('<I', 0x3c554f8) +
                          b'\x8b\x40\x60\xa3' + struct.pack('<I', 0x3c554fc) + b'\xc3')
    if exe.read(DIRECT_AHEAD_INITIALIZER, len(direct_initializer)) != direct_initializer:
        raise ValueError('Big direct-ahead initializer byte proof changed at 0x7ce820')
    direct_ahead_objects = [{'index': index,
                             'object': importer.object(dll.unpack('<I', objects_table + 4 * index)[0])}
                            for index in DIRECT_AHEAD_ROWS]
    # The initialization-effect child copies three object rows and the shape
    # motion; rows 26/27/28 are the sibling, original and morphed faces.
    effect_objects = [{'index': index,
                       'object': importer.object(object_declarations[index])}
                      for index in EFFECT_ROWS]
    motions_table = export(dll, '___BIG_MOTIONS')
    effect_motion_address = dll.unpack('<I', motions_table + 4 * EFFECT_MOTION_ROW)[0]
    # The Big effect motion carries normal factors whose keyframe pointer stride
    # is 12 bytes, one zero vector per keyframe; the shape factors use the
    # morphed object's vertex counts.
    effect_motion = importer.shape_motion(
        effect_motion_address,
        importer.object_vertex_counts(object_declarations[EFFECT_ROWS[-1]]),
        normal_vertices=1)
    swap_object = {'index': SWAP_OBJECT_ROW,
                   'object': importer.object(object_declarations[SWAP_OBJECT_ROW])}
    swap_models = [{'index': index,
                    'model': importer.model(dll.unpack('<I', models_table + 4 * index)[0])}
                   for index in SWAP_MODEL_ROWS]
    collision = exe.read(COLLISION_ADDRESS, COLLISION_BYTES)
    # Import recipe 14 (the fall request 0x0e) last, so every existing Big record
    # keeps its identity and the canonical prefix stays byte-identical. The fold
    # proves recipe 14 binds declaration 13; a constructed or unknown marker would
    # be a producer-proved-but-unavailable boundary, not an invented payload.
    fall_declaration = rows[FALL_RECIPE]['declaration']
    if not isinstance(fall_declaration, int):
        raise ValueError('Big fall recipe has no declaration')
    fall_address = declarations[fall_declaration]
    fall_root, fall_motion = dll.unpack('<II', fall_address)
    _, fall_frames, fall_channels, fall_interpolation = dll.unpack('<IIHH', fall_motion)
    fall_object_count = importer.animated_objects(fall_root)
    pre_fall_records = list(importer.records)
    fall_identity = importer.action(fall_address)
    if importer.records[:len(pre_fall_records)] != pre_fall_records:
        raise ValueError('Big fall append changed an existing Big record')
    fall_closure = {'recipe': FALL_RECIPE, 'declaration': fall_declaration,
        'declaration_marker': rows[FALL_RECIPE]['declaration_marker'],
        'source_action': hex(fall_address), 'source_object': hex(fall_root),
        'source_motion': hex(fall_motion), 'object_count': fall_object_count,
        'frames': fall_frames, 'channels': fall_channels,
        'interpolation': fall_interpolation, 'action': fall_identity,
        'round_trip_exact': True,
        'weld_rows': 'recipe 14 shares the 17 BIG_WELD rows imported once above'}
    # Every declaration now reflects the reached closures: Stand (request 0) and
    # the fall recipe 14 payload. The rest keep explicit unavailable boundaries.
    declaration_metadata = []
    for index, address in enumerate(declarations):
        identity = importer.ids.get(('action', address, 1)) if address else None
        declaration_metadata.append({'index': index,
            'status': 'known_null' if not address else 'loaded' if identity else 'unavailable',
            'action': identity,
            'resource_boundary': None if not address or identity else
                {'component': 'CHRMODELS', 'source_address': hex(address),
                 'reason': 'payload outside reached constructor closure'}})
    constructed = {'status': 'unavailable', 'action': None,
                   'resource_boundary': {'component': 'constructed_action',
                       'source_address': hex(CONSTRUCTED_ADDRESS),
                       'reason': 'recipe96 payload outside reached request0 closure'},
                   'producer_proved': True}
    for row in rows:
        if row['declaration'] == 'constructed':
            binding = constructed
        elif row['declaration'] == 'known_null':
            binding = {'status': 'known_null', 'action': None, 'resource_boundary': None}
        else:
            binding = declaration_metadata[row['declaration']]
        row.update({key: copy.deepcopy(binding[key]) for key in ('status', 'action', 'resource_boundary')})
    restored = b''.join(struct.pack('<IBbHII',
        CONSTRUCTED_ADDRESS if r['declaration'] == 'constructed' else
        0 if r['declaration'] == 'known_null' else declarations[r['declaration']],
        r['object_count'], r['mode'], r['next'], int(r['transition_bits'], 16),
        int(r['speed_bits'], 16)) for r in rows)
    if restored != recipe_raw:
        raise ValueError('Big recipe metadata inverse proof failed')
    importer.verify_round_trip()
    if importer.records[:len(old_records)] != old_records or actions != old_bindings:
        raise ValueError('Big append changed an existing record or binding')
    if sorted(importer.evidence[:len(old_evidence)], key=lambda r: r['id']) != \
            sorted(old_evidence, key=lambda r: r['id']):
        raise ValueError('Big append changed existing record metadata')
    metadata = {'version': 1, 'pack_schema': 'SDXACT03', 'character': 7,
        'initial_animation_export_index': stand_declaration,
        'initial_animation_action': initial,
        'declarations': declaration_metadata, 'constructed_action': construction,
        'recipes': rows, 'joins': joins, 'fall_closure': fall_closure,
        'equipment_objects': equipment_objects, 'equipment_models': equipment_models,
        'direct_ahead_objects': direct_ahead_objects,
        'effect_objects': effect_objects, 'effect_motion': effect_motion,
        'effect_motion_normals': {'vertex_array': 1,
            'reason': 'source normal keyframes point at one zero vector each; nodes without factors stay zero'},
        'swap_object': swap_object, 'swap_models': swap_models,
        'collision_words': list(struct.unpack('<36I', collision)),
        'texture_character': 7}
    proof = {'version': 1, 'source_dll_sha256': dll.sha256, 'source_game_sha256': exe.sha256,
        'prefix': {'records': len(old_records), 'bytes': len(old_bytes),
                   'pack_sha256': digest(old_bytes)},
        'appended_ids': list(range(len(old_records) + 1, len(importer.records) + 1)),
        'recipe_declarations': recipe_proof, 'weld_declarations': weld_proof,
        'stand': {'action': hex(declarations[stand_declaration]), 'object': hex(stand_object),
                  'motion': hex(stand_motion), 'object_count': stand_count,
                  'frames': stand_frames, 'channels': stand_channels,
                  'interpolation': stand_interpolation},
        'fall_closure': fall_closure,
        'constructed_action': construction,
        'direct_ahead_initializer': {'address': hex(DIRECT_AHEAD_INITIALIZER),
                                     'rows': list(DIRECT_AHEAD_ROWS),
                                     'bytes': exe.read(DIRECT_AHEAD_INITIALIZER,
                                                       len(direct_initializer)).hex(),
                                     'objects': direct_ahead_objects},
        'effect_closure': {
            'object_rows': list(EFFECT_ROWS), 'objects': effect_objects,
            'motion_row': EFFECT_MOTION_ROW,
            'motion_address': hex(effect_motion_address),
            'motion': effect_motion,
            'motion_normal_vertex_array': 1,
            'swap_object': swap_object, 'swap_models': swap_models,
            'models_table': hex(models_table), 'motions_table': hex(motions_table)},
        'source_declarations': [
            {'address': hex(COLLISION_ADDRESS), 'size': len(collision),
             'sha256': digest(collision), 'bytes': collision.hex()}],
        'limits': ['Only the reached request0 and fall request0e action payloads are appended; the other recipes retain explicit unavailable boundaries.',
                   'Recipe96 constructor is statically proved; its payload is not claimed loaded.',
                   'Equipment objects, fishing behavior and display remain native lower dependencies.',
                   'No actor, renderer, GPU, native application, N3b or full-gate claim.']}
    return metadata, proof
