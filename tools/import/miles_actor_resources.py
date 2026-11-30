"""Append the reached Miles mode-zero asset closure to sonic-selection.actions.

Reads only user-owned, hash-pinned source images. No original code is executed.
Existing record IDs and bindings are unchanged; Miles declarations whose payload
is outside the reached request-0, fall-0x13 and prop-0x29 closures keep explicit
unavailable boundaries.
"""
import copy
import struct

from gamma_actor_resources import pack_bytes
from sonic_actor_resources import bss, digest
from character_actions import export
from miles_declarations import (CONSTRUCTED_ADDRESS, DECLARATIONS, OBJECT_DECLARATIONS,
                                OBJECT_SLOT, recipes, weld)

CONSTRUCTOR = 0x7d2370
CONSTRUCTED_MOTION = 0x9c1fc0
COLLISION_ADDRESS = 0x91a9e8
COLLISION_BYTES = 5 * 48
# The fall transition stores MD_MILES_FALL and request 0x13 (19). Recipe and
# declaration indices are different spaces; miles_declarations.recipes proves
# the mapping from the sentinel fold of the Miles action initializer.
FALL_RECIPE = 19
# MilesCheckNextAction sub-mode 49 stores MD_MILES_PROP and request 0x29 (41).
# Recipe 41 resolves through declaration 20, and its action object is
# MILES_OBJECTS row 1, one of the two Tails_Jiggle_Main source rows.
PROP_RECIPE = 41
# The recovered common tail mutates these object rows and the model words of
# rows 62/63; the weld patch rewrites join rows 8, 9, 20 and 21.
TAIL_OBJECT_ROWS = (28, 31, 48, 51, 62, 63)
SIBLING_OBJECT_ROWS = (32, 34, 52, 54, 60, 61, 64, 65)
TAIL_MODEL_ROWS = (0, 1, 14)
# MilesDisplay's tails interpolation adjusts these object rows. Rows 14/15 are
# the idle pair; rows 16/17 are the fade-driven pair.
INTERPOLATION_OBJECT_ROWS = (14, 15)
FADE_OBJECT_ROWS = (12, 13)
FADE_BRANCH_OBJECT_ROWS = (16, 17)
# Backing1 #0x45d9d0: the fade tail morphs these MILES_MODELS rows (7..13).
TAIL_MORPH_MODEL_ROWS = (7, 8, 9, 10, 11, 12, 13)
# MilesInitializationEffect 0x45e470 stores MILES_OBJECTS row 70 and
# MILES_MOTIONS[0] in the 32-byte face work; its per-tick main 0x45bb80 selects
# the 66/67 or 68/69 sibling pair before running the shared executor 0x440560.
EFFECT_OBJECT_ROWS = (66, 67, 68, 69, 70)
EFFECT_MOTION_ROWS = (0,)
# Tails_Jiggle_Main 0x45b840 points MILES_OBJECTS rows 4 and 5 at the deformed
# MILES_MODELS[4]; Tails_Jiggle_Delete restores models 2 and 3. The source
# vertices come from model 2 or 3 according to the requested action's object,
# compared against MILES_OBJECTS rows 0 and 1.
JIGGLE_OBJECT_ROWS = (4, 5)
JIGGLE_MODEL_ROWS = (2, 3, 4)
JIGGLE_SOURCE_OBJECT_ROWS = (0, 1)


def constructed_action(exe, dll, sources, object_table):
    code = (b'\xa1' + struct.pack('<I', OBJECT_SLOT) + b'\x8b\x08\x89\x0d' +
            struct.pack('<I', CONSTRUCTED_ADDRESS) + b'\xc7\x05' +
            struct.pack('<II', CONSTRUCTED_ADDRESS + 4, CONSTRUCTED_MOTION) + b'\xc3')
    if exe.read(CONSTRUCTOR, len(code)) != code:
        raise ValueError('Miles constructed action initializer byte proof changed at 0x7d2370')
    root = dll.unpack('<I', object_table)[0]
    logical = struct.pack('<II', root, CONSTRUCTED_MOTION)
    sources.derived[CONSTRUCTED_ADDRESS] = logical
    proof = {'character': 2, 'ordinal': 'recipe89', 'model_export': '___MILES_OBJECTS',
             'model_index': 0, 'constructor_address': hex(CONSTRUCTOR),
             'constructor_bytes': code.hex(), 'constructor_sha256': digest(code),
             'destination_provenance': hex(CONSTRUCTED_ADDRESS),
             'model_provenance': hex(root), 'motion_provenance': hex(CONSTRUCTED_MOTION),
             'initialized_action_words': logical.hex(),
             'initial_zero_fill': bss(exe, CONSTRUCTED_ADDRESS, 8),
             'origin': 'statically reconstructed initializer; not original BSS payload bytes'}
    sources.constructions.append(proof)
    return proof


def append_miles(dll, exe, importer, actions):
    importer.verify_round_trip()
    old_records = list(importer.records)
    old_bindings = list(actions)
    old_evidence = copy.deepcopy(importer.evidence)
    old_bytes = pack_bytes(importer, actions)
    sources = importer.image
    object_table = export(dll, '___MILES_OBJECTS')
    action_table = export(dll, '___MILES_ACTIONS')
    declarations = list(dll.unpack('<%dI' % DECLARATIONS, action_table))
    rows, recipe_raw, recipe_proof = recipes(exe, action_table, declarations)
    construction = constructed_action(exe, dll, sources, object_table)
    if [r['row'] for r in rows if r['declaration'] == 'constructed'] != [89]:
        raise ValueError('Miles constructed recipe identity changed')
    stand_declaration = rows[0]['declaration']
    if not isinstance(stand_declaration, int):
        raise ValueError('Miles request0 recipe has no declaration')
    stand_object, stand_motion = dll.unpack('<II', declarations[stand_declaration])
    _, stand_frames, stand_channels, stand_interpolation = dll.unpack('<IIHH', stand_motion)
    stand_count = importer.animated_objects(stand_object)
    initial = importer.action(declarations[stand_declaration])
    # Import the fall request 0x13 (recipe 19) before the declaration table is
    # rebuilt, so its declaration binds. A constructed or unknown marker stays a
    # producer-proved-but-unavailable boundary, never an invented payload.
    fall_declaration = rows[FALL_RECIPE]['declaration']
    if not isinstance(fall_declaration, int):
        raise ValueError('Miles fall recipe has no declaration')
    fall_address = declarations[fall_declaration]
    fall_root, fall_motion = dll.unpack('<II', fall_address)
    _, fall_frames, fall_channels, fall_interpolation = dll.unpack('<IIHH', fall_motion)
    fall_object_count = importer.animated_objects(fall_root)
    pre_fall_records = list(importer.records)
    fall_identity = importer.action(fall_address)
    if importer.records[:len(pre_fall_records)] != pre_fall_records:
        raise ValueError('Miles fall append changed an existing Miles record')
    fall_closure = {'recipe': FALL_RECIPE, 'declaration': fall_declaration,
        'declaration_marker': rows[FALL_RECIPE]['declaration_marker'],
        'source_action': hex(fall_address), 'source_object': hex(fall_root),
        'source_motion': hex(fall_motion), 'object_count': fall_object_count,
        'frames': fall_frames, 'channels': fall_channels,
        'interpolation': fall_interpolation, 'action': fall_identity,
        'round_trip_exact': True,
        'weld_rows': 'recipe 19 shares the 30 Miles weld rows imported once above'}
    # Import the prop request 0x29 (recipe 41) closure before the declaration
    # table is rebuilt, so its declaration binds. Tails_Jiggle_Main resolves the
    # current request's action object against MILES_OBJECTS rows 0/1, and
    # sub-mode 49 stores this request, so a loaded row is what lets the tick run.
    prop_declaration = rows[PROP_RECIPE]['declaration']
    if not isinstance(prop_declaration, int):
        raise ValueError('Miles prop recipe has no declaration')
    prop_address = declarations[prop_declaration]
    prop_root, prop_motion = dll.unpack('<II', prop_address)
    _, prop_frames, prop_channels, prop_interpolation = dll.unpack('<IIHH', prop_motion)
    prop_object_count = importer.animated_objects(prop_root)
    pre_prop_records = list(importer.records)
    prop_identity = importer.action(prop_address)
    if importer.records[:len(pre_prop_records)] != pre_prop_records:
        raise ValueError('Miles prop append changed an existing Miles record')
    prop_closure = {'recipe': PROP_RECIPE, 'declaration': prop_declaration,
        'declaration_marker': rows[PROP_RECIPE]['declaration_marker'],
        'source_action': hex(prop_address), 'source_object': hex(prop_root),
        'source_motion': hex(prop_motion), 'object_count': prop_object_count,
        'frames': prop_frames, 'channels': prop_channels,
        'interpolation': prop_interpolation, 'action': prop_identity,
        'round_trip_exact': True,
        'weld_rows': 'recipe 41 shares the 30 Miles weld rows imported once above'}
    # Every declaration now reflects the reached closures: Stand (request 0),
    # the fall recipe 19 and the prop recipe 41 payloads. The rest keep explicit
    # unavailable boundaries.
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
                       'reason': 'recipe89 payload outside reached request0 closure'},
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
        raise ValueError('Miles recipe metadata inverse proof failed')
    object_declarations = list(dll.unpack('<%dI' % OBJECT_DECLARATIONS, object_table))
    weld_raw, weld_proof = weld(exe, object_table, object_declarations)
    joins = []
    for index in range(30):
        obj, src, dst, vertices, mode, srcnode, dstnode, original, pairs = \
            struct.unpack_from('<IIIBbBBII', weld_raw, 24 * index)
        if any((srcnode, dstnode, original)):
            raise ValueError(f'unsupported Miles weld resource at row {index}')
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
            raise ValueError('Miles weld inverse proof failed')
        joins.append(entry)
    # The common tail mutates six MILES_OBJECTS rows, assigns eight object
    # identities and reads three MILES_MODELS rows.
    tail_objects = [{'index': index,
                     'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
                    for index in TAIL_OBJECT_ROWS]
    sibling_objects = [{'index': index,
                        'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
                       for index in SIBLING_OBJECT_ROWS]
    model_table = export(dll, '___MILES_MODELS')
    tail_models = [{'index': index,
                    'model': importer.model(dll.unpack('<I', model_table + 4 * index)[0])}
                   for index in TAIL_MODEL_ROWS]
    interpolation_objects = [
        {'index': index,
         'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
        for index in INTERPOLATION_OBJECT_ROWS]
    fade_objects = [
        {'index': index,
         'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
        for index in FADE_OBJECT_ROWS]
    fade_branch_objects = [
        {'index': index,
         'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
        for index in FADE_BRANCH_OBJECT_ROWS]
    morph_models = [
        {'index': index,
         'model': importer.model(dll.unpack('<I', model_table + 4 * index)[0])}
        for index in TAIL_MORPH_MODEL_ROWS]
    effect_objects = [
        {'index': index,
         'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
        for index in EFFECT_OBJECT_ROWS]
    motion_table = export(dll, '___MILES_MOTIONS')
    effect_motions = []
    for index in EFFECT_MOTION_ROWS:
        address = dll.unpack('<I', motion_table + 4 * index)[0]
        # Row 70 is the morph buffer whose pre-order model vertex counts order
        # the motion's MDATA2 parts; only the root part carries shape keys.
        counts = importer.object_vertex_counts(
            dll.unpack('<I', object_table + 4 * EFFECT_OBJECT_ROWS[-1])[0])
        effect_motions.append({'index': index,
                               'motion': importer.shape_motion(address, counts)})
    jiggle_objects = [
        {'index': index,
         'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
        for index in JIGGLE_OBJECT_ROWS]
    jiggle_models = [
        {'index': index,
         'model': importer.model(dll.unpack('<I', model_table + 4 * index)[0])}
        for index in JIGGLE_MODEL_ROWS]
    jiggle_source_objects = [
        {'index': index,
         'object': importer.object(dll.unpack('<I', object_table + 4 * index)[0])}
        for index in JIGGLE_SOURCE_OBJECT_ROWS]
    # The two auxiliary sensor initializers copy MILES_OBJECTS rows 6/9/8 and
    # 7/10/11 into the 0x3c49d78 and 0x3c49d84 tables their children read.
    direct_code_a = bytes.fromhex(
        'a124d1aa038b4818890d789dc4038b502489157c9dc4038b4020a3809dc403c3')
    direct_code_b = bytes.fromhex(
        'a124d1aa038b481c890d849dc4038b50288915889dc4038b402ca38c9dc403c3')
    if exe.read(0x7c6d40, len(direct_code_a)) != direct_code_a:
        raise ValueError('Miles first direct-ahead declaration bytes changed')
    if exe.read(0x7c6d60, len(direct_code_b)) != direct_code_b:
        raise ValueError('Miles second direct-ahead declaration bytes changed')
    direct_ahead_objects = [importer.object(object_declarations[index])
                            for index in (6, 9, 8)]
    direct_ahead_objects_b = [importer.object(object_declarations[index])
                              for index in (7, 10, 11)]
    collision = exe.read(COLLISION_ADDRESS, COLLISION_BYTES)
    importer.verify_round_trip()
    if importer.records[:len(old_records)] != old_records or actions != old_bindings:
        raise ValueError('Miles append changed an existing record or binding')
    if sorted(importer.evidence[:len(old_evidence)], key=lambda r: r['id']) != \
            sorted(old_evidence, key=lambda r: r['id']):
        raise ValueError('Miles append changed existing record metadata')
    metadata = {'version': 1, 'pack_schema': 'SDXACT03', 'character': 2,
        'initial_animation_export_index': stand_declaration,
        'initial_animation_action': initial,
        'declarations': declaration_metadata, 'constructed_action': construction,
        'recipes': rows, 'joins': joins, 'tail_objects': tail_objects,
        'fall_closure': fall_closure, 'prop_closure': prop_closure,
        'sibling_objects': sibling_objects, 'tail_models': tail_models,
        'interpolation_objects': interpolation_objects,
        'fade_objects': fade_objects, 'fade_branch_objects': fade_branch_objects,
        'morph_models': morph_models,
        'effect_objects': effect_objects, 'effect_motions': effect_motions,
        'jiggle_objects': jiggle_objects, 'jiggle_models': jiggle_models,
        'jiggle_source_objects': jiggle_source_objects,
        'direct_ahead_objects': direct_ahead_objects,
        'direct_ahead_objects_b': direct_ahead_objects_b,
        'collision_words': list(struct.unpack('<%dI' % (COLLISION_BYTES // 4), collision)),
        'texture_character': 2}
    proof = {'version': 1, 'source_dll_sha256': dll.sha256, 'source_game_sha256': exe.sha256,
        'prefix': {'records': len(old_records), 'bytes': len(old_bytes),
                   'pack_sha256': digest(old_bytes)},
        'appended_ids': list(range(len(old_records) + 1, len(importer.records) + 1)),
        'recipe_declarations': recipe_proof, 'weld_declarations': weld_proof,
        'stand': {'action': hex(declarations[stand_declaration]), 'object': hex(stand_object),
                  'motion': hex(stand_motion), 'object_count': stand_count,
                  'frames': stand_frames, 'channels': stand_channels,
                  'interpolation': stand_interpolation},
        'fall_closure': fall_closure, 'prop_closure': prop_closure,
        'constructed_action': construction,
        'source_declarations': [
            {'address': hex(COLLISION_ADDRESS), 'size': len(collision),
             'sha256': digest(collision), 'bytes': collision.hex()},
            {'name': 'MilesDirectAheadModelsA', 'source_address': '0x7c6d40',
             'rows': [6, 9, 8], 'objects': direct_ahead_objects,
             'bytes': direct_code_a.hex()},
            {'name': 'MilesDirectAheadModelsB', 'source_address': '0x7c6d60',
             'rows': [7, 10, 11], 'objects': direct_ahead_objects_b,
             'bytes': direct_code_b.hex()}],
        'limits': ['Only the reached request0, fall request0x13 and prop request0x29 action payloads are appended; the other recipes retain explicit unavailable boundaries.',
                   'Recipe89 constructor is statically proved; its payload is not claimed loaded.',
                   'Tail objects, display and destructor remain native lower dependencies.',
                   'Interpolation rows 14/15 and fade rows 16/17 are imported; the 0x45d9d0 morph callees stay shared engine seams.',
                   'Initialization effect rows 66..70 and MILES_MOTIONS[0] are imported; the shared executor morph branches remain named seams.',
                   'Jiggle models 2/3/4 and source object rows 0/1 are imported; the tail vertex deformation is a native seam.',
                   'No actor, renderer, GPU, native application, N3b or full-gate claim.']}
    return metadata, proof
