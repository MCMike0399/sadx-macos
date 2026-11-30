"""Append the reached Knuckles mode-zero asset closure to sonic-selection.actions.

Reads only user-owned, hash-pinned source images. No original code is executed.
Existing record IDs and bindings are unchanged; Knuckles declarations whose payload
is outside the reached request-0 closure keep explicit unavailable boundaries.
"""
import copy
import struct

from gamma_actor_resources import pack_bytes
from sonic_actor_resources import bss, digest
from character_actions import export
from knuckles_declarations import (CONSTRUCTED_ADDRESS, DECLARATIONS, OBJECT_DECLARATIONS,
                                   OBJECT_SLOT, recipes, weld)

CONSTRUCTOR = 0x7d2350
CONSTRUCTED_MOTION = 0x9c1850
COLLISION_ADDRESS = 0x91bd30
COLLISION_BYTES = 5 * 48
# The fall transition stores MD_KNUCK_FALL and request 0x13 (19). Recipe and
# declaration indices are different spaces; knuckles_declarations.recipes
# proves the mapping from the sentinel fold of the Knuckles action initializer.
FALL_RECIPE = 19


def constructed_action(exe, dll, sources, object_table):
    code = (b'\xa1' + struct.pack('<I', OBJECT_SLOT) + b'\x8b\x08\x89\x0d' +
            struct.pack('<I', CONSTRUCTED_ADDRESS) + b'\xc7\x05' +
            struct.pack('<II', CONSTRUCTED_ADDRESS + 4, CONSTRUCTED_MOTION) + b'\xc3')
    if exe.read(CONSTRUCTOR, len(code)) != code:
        raise ValueError('Knuckles constructed action initializer byte proof changed at 0x7d2350')
    root = dll.unpack('<I', object_table)[0]
    logical = struct.pack('<II', root, CONSTRUCTED_MOTION)
    sources.derived[CONSTRUCTED_ADDRESS] = logical
    proof = {'character': 3, 'ordinal': 'recipe36', 'model_export': '___KNUCKLES_OBJECTS',
             'model_index': 0, 'constructor_address': hex(CONSTRUCTOR),
             'constructor_bytes': code.hex(), 'constructor_sha256': digest(code),
             'destination_provenance': hex(CONSTRUCTED_ADDRESS),
             'model_provenance': hex(root), 'motion_provenance': hex(CONSTRUCTED_MOTION),
             'initialized_action_words': logical.hex(),
             'initial_zero_fill': bss(exe, CONSTRUCTED_ADDRESS, 8),
             'origin': 'statically reconstructed initializer; not original BSS payload bytes'}
    sources.constructions.append(proof)
    return proof


def append_knuckles(dll, exe, importer, actions):
    importer.verify_round_trip()
    old_records = list(importer.records)
    old_bindings = list(actions)
    old_evidence = copy.deepcopy(importer.evidence)
    old_bytes = pack_bytes(importer, actions)
    sources = importer.image
    object_table = export(dll, '___KNUCKLES_OBJECTS')
    action_table = export(dll, '___KNUCKLES_ACTIONS')
    declarations = list(dll.unpack('<%dI' % DECLARATIONS, action_table))
    rows, recipe_raw, recipe_proof = recipes(exe, action_table, declarations)
    construction = constructed_action(exe, dll, sources, object_table)
    if [r['row'] for r in rows if r['declaration'] == 'constructed'] != [36]:
        raise ValueError('Knuckles constructed recipe identity changed')
    if [r['row'] for r in rows if r['declaration'] == 'known_null'] != [39, 40]:
        raise ValueError('Knuckles null recipe identity changed')
    stand_declaration = rows[0]['declaration']
    if not isinstance(stand_declaration, int):
        raise ValueError('Knuckles request0 recipe has no declaration')
    stand_object, stand_motion = dll.unpack('<II', declarations[stand_declaration])
    _, stand_frames, stand_channels, stand_interpolation = dll.unpack('<IIHH', stand_motion)
    stand_count = importer.animated_objects(stand_object)
    initial = importer.action(declarations[stand_declaration])
    # Import the fall request 0x13 (recipe 19) before the declaration table is
    # rebuilt, so its declaration binds. A constructed or unknown marker stays a
    # producer-proved-but-unavailable boundary, never an invented payload.
    fall_declaration = rows[FALL_RECIPE]['declaration']
    if not isinstance(fall_declaration, int):
        raise ValueError('Knuckles fall recipe has no declaration')
    fall_address = declarations[fall_declaration]
    fall_root, fall_motion = dll.unpack('<II', fall_address)
    _, fall_frames, fall_channels, fall_interpolation = dll.unpack('<IIHH', fall_motion)
    fall_object_count = importer.animated_objects(fall_root)
    pre_fall_records = list(importer.records)
    fall_identity = importer.action(fall_address)
    if importer.records[:len(pre_fall_records)] != pre_fall_records:
        raise ValueError('Knuckles fall append changed an existing Knuckles record')
    fall_closure = {'recipe': FALL_RECIPE, 'declaration': fall_declaration,
        'declaration_marker': rows[FALL_RECIPE]['declaration_marker'],
        'source_action': hex(fall_address), 'source_object': hex(fall_root),
        'source_motion': hex(fall_motion), 'object_count': fall_object_count,
        'frames': fall_frames, 'channels': fall_channels,
        'interpolation': fall_interpolation, 'action': fall_identity,
        'round_trip_exact': True,
        'weld_rows': 'recipe 19 shares the 30 Knuckles weld rows imported once above'}
    # Every declaration now reflects the reached closures: Stand (request 0) and
    # the fall recipe 19 payload. The rest keep explicit unavailable boundaries.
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
                       'reason': 'recipe36 payload outside reached request0 closure'},
                   'producer_proved': True}
    for row in rows:
        if row['declaration'] == 'constructed':
            binding = constructed
        elif row['declaration'] == 'known_null':
            binding = {'status': 'known_null', 'action': None, 'resource_boundary': None}
        else:
            binding = declaration_metadata[row['declaration']]
        row.update({key: copy.deepcopy(binding[key])
                    for key in ('status', 'action', 'resource_boundary')})
    restored = b''.join(struct.pack('<IBbHII',
        CONSTRUCTED_ADDRESS if r['declaration'] == 'constructed' else
        0 if r['declaration'] == 'known_null' else declarations[r['declaration']],
        r['object_count'], r['mode'], r['next'], int(r['transition_bits'], 16),
        int(r['speed_bits'], 16)) for r in rows)
    if restored != recipe_raw:
        raise ValueError('Knuckles recipe metadata inverse proof failed')
    object_declarations = list(dll.unpack('<%dI' % OBJECT_DECLARATIONS, object_table))
    weld_raw, weld_proof = weld(exe, object_table, object_declarations)
    joins = []
    for index in range(30):
        obj, src, dst, vertices, mode, srcnode, dstnode, original, pairs = \
            struct.unpack_from('<IIIBbBBII', weld_raw, 24 * index)
        if any((srcnode, dstnode, original)):
            raise ValueError(f'unsupported Knuckles weld resource at row {index}')
        entry = {'object': importer.object(obj) if obj else 0,
                 'source_object': importer.object(src) if src else 0,
                 'destination_object': importer.object(dst) if dst else 0,
                 'vertex_count': vertices, 'input_mode': mode,
                 'source_node': srcnode, 'destination_node': dstnode,
                 'original_vertices': 0,
                 'vertex_pairs': importer.array('indices', pairs, 2 * vertices, 2)
                 if pairs else 0}
        inverse = struct.pack('<IIIBbBBII',
            *[importer.source_addresses[entry[k]] if entry[k] else 0
              for k in ('object', 'source_object', 'destination_object')],
            vertices, mode, srcnode, dstnode, original,
            importer.source_addresses[entry['vertex_pairs']]
            if entry['vertex_pairs'] else 0)
        if inverse != weld_raw[24 * index:24 * (index + 1)]:
            raise ValueError('Knuckles weld inverse proof failed')
        joins.append(entry)
    # Equipment tail identities: KNUCKLES_OBJECTS rows 58..73 and
    # KNUCKLES_MODELS rows 0..22 are the only table entries the upgrade update
    # reads. The source object rows are all live pointers on this build.
    models_table = export(dll, '___KNUCKLES_MODELS')
    equipment_objects = []
    for index in range(58, 74):
        address = dll.unpack('<I', object_table + 4 * index)[0]
        if not address:
            raise ValueError(f'Knuckles equipment object row {index} is null')
        equipment_objects.append({'index': index, 'object': importer.object(address)})
    equipment_models = []
    for index in range(23):
        address = dll.unpack('<I', models_table + 4 * index)[0]
        if not address:
            raise ValueError(f'Knuckles equipment model row {index} is null')
        equipment_models.append({'index': index, 'model': importer.model(address)})
    equipment_source = {
        'objects': {'export': hex(object_table), 'rows': list(range(58, 74)),
                    'bytes': dll.read(object_table + 4 * 58, 4 * 16).hex()},
        'models': {'export': hex(models_table), 'rows': list(range(23)),
                   'bytes': dll.read(models_table, 4 * 23).hex()}}
    # KnucklesDirectAheadModels: the setter copies KNUCKLES_OBJECTS rows 51, 53
    # and 52 into the 0x3c52d58 table the auxiliary initializer reads. The rows
    # are appended after every existing declaration so earlier identities stay
    # byte identical.
    direct_code = bytes.fromhex(
        'a11ccfa7038b88cc000000890d582dc5038b90d400000089155c2dc503'
        '8b80d0000000a3602dc503')
    if exe.read(0x7c9480, len(direct_code)) != direct_code:
        raise ValueError('Knuckles direct-ahead declaration bytes changed')
    direct_ahead = [importer.object(object_declarations[index]) for index in (51, 53, 52)]
    # Knuckles_ChildTaskA copies KNUCKLES_OBJECTS rows 54..56 and
    # KNUCKLES_MOTIONS[0] into the shared 0x20-byte face work. The effect
    # objects and their two-factor shape motion are appended after every
    # existing record, so the earlier identities stay byte identical.
    effect_objects = [importer.object(object_declarations[index]) for index in (54, 55, 56)]
    motion_table = export(dll, '___KNUCKLES_MOTIONS')
    effect_motion_address = dll.unpack('<I', motion_table)[0]
    effect_motion = importer.shape_motion(
        effect_motion_address, importer.object_vertex_counts(object_declarations[56]))
    # Knuckles_ChildTaskB 0x473ce0 compares the current action's root object with
    # KNUCKLES_OBJECTS rows 0 and 1, deforms KNUCKLES_MODELS[4] or [5] into the
    # shared copy KNUCKLES_MODELS[6], and swaps KNUCKLES_OBJECTS rows 49 and 50
    # onto that copy. The 0x7c94b0 initializer stores the three model pointers;
    # its operands prove the model mapping rather than any assumed table order.
    child_b_init = bytes.fromhex('a118cfa7038b4818890d9032c5038b501089159432c503'
                                 '8b4014a39832c503c3')
    if exe.read(0x7c94b0, len(child_b_init)) != child_b_init:
        raise ValueError('Knuckles child-task model initializer bytes changed')
    child_b_source_objects = [importer.object(object_declarations[index]) for index in (0, 1)]
    child_b_objects = [importer.object(object_declarations[index]) for index in (49, 50)]
    child_b_models = [importer.model(dll.unpack('<I', models_table + 4 * index)[0])
                      for index in (4, 5, 6)]
    collision = exe.read(COLLISION_ADDRESS, COLLISION_BYTES)
    importer.verify_round_trip()
    if importer.records[:len(old_records)] != old_records or actions != old_bindings:
        raise ValueError('Knuckles append changed an existing record or binding')
    if sorted(importer.evidence[:len(old_evidence)], key=lambda r: r['id']) != \
            sorted(old_evidence, key=lambda r: r['id']):
        raise ValueError('Knuckles append changed existing record metadata')
    metadata = {'version': 1, 'pack_schema': 'SDXACT03', 'character': 3,
        'initial_animation_export_index': stand_declaration,
        'initial_animation_action': initial,
        'declarations': declaration_metadata, 'constructed_action': construction,
        'recipes': rows, 'joins': joins,
        'fall_closure': fall_closure,
        'equipment_objects': equipment_objects, 'equipment_models': equipment_models,
        'direct_ahead_objects': direct_ahead,
        'effect_objects': effect_objects, 'effect_motion': effect_motion,
        'child_b_source_objects': child_b_source_objects, 'child_b_objects': child_b_objects,
        'child_b_models': child_b_models,
        'collision_words': list(struct.unpack('<%dI' % (COLLISION_BYTES // 4), collision)),
        'texture_character': 3}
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
        'constructed_action': construction, 'equipment_tables': equipment_source,
        'source_declarations': [
            {'address': hex(COLLISION_ADDRESS), 'size': len(collision),
             'sha256': digest(collision), 'bytes': collision.hex()},
            {'name': 'KnucklesDirectAheadModels', 'source_address': '0x7c9480',
             'rows': [51, 53, 52], 'objects': direct_ahead,
             'bytes': direct_code.hex()},
            {'name': 'KnucklesInitializationEffectObjects', 'source_table': hex(object_table),
             'rows': [54, 55, 56], 'objects': effect_objects,
             'bytes': dll.read(object_table + 4 * 54, 4 * 3).hex()},
            {'name': 'KnucklesInitializationEffectMotion', 'source_table': hex(motion_table),
             'source_address': hex(effect_motion_address), 'motion': effect_motion,
             'bytes': dll.read(effect_motion_address, 12).hex()},
            {'name': 'KnucklesChildTaskBModelInitializer', 'source_address': '0x7c94b0',
             'models': child_b_models, 'model_rows': [6, 4, 5],
             'source_objects': child_b_source_objects, 'source_object_rows': [0, 1],
             'objects': child_b_objects, 'object_rows': [49, 50],
             'bytes': child_b_init.hex(),
             'object_bytes': dll.read(object_table + 4 * 0, 4 * 2).hex(),
             'object_rows_49_50_bytes': dll.read(object_table + 4 * 49, 4 * 2).hex(),
             'model_bytes': dll.read(models_table + 4 * 4, 4 * 3).hex()}],
        'limits': ['Only the reached request0 and fall request0x13 action payloads are appended; the other recipes retain explicit unavailable boundaries.',
                   'Recipe36 constructor is statically proved; its payload is not claimed loaded.',
                   'Tail, display and destructor remain native lower dependencies.',
                   'No actor, renderer, GPU, native application, N3b or full-gate claim.']}
    return metadata, proof
