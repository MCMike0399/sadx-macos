"""Tails_Jiggle_Main's arithmetic core against the pinned sonic.exe.

Unicorn runs 0x45b840 from its normal entry to the angle store at 0x45b9df. The
tail vertex deformation after that point is not run. The source njCos callee is
patched to load a case value, and the angle it receives is recorded. The player
speed magnitude, vertical-speed clamp, dead-zone damping, phase advance and the
tail rotation angle are then compared with the native `advance_jiggle`.

The development cohort includes the curated cases; the holdout cohort is
generated from its own seed without them. Use --holdout-cases 0 while
iterating.
"""
import argparse
import ctypes
import hashlib
import json
import random
import struct
import sys
from pathlib import Path

import unicorn as uc
from unicorn.x86_const import *

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'lib'))
from pe_image import PEImage

SOURCE_SHA = '6b0937caa0151287c182fcd8cd02b89ea464bd33a13a081c1220fa791f24cd74'
ENTRY, STOP = 0x45b840, 0x45b9df
NJ_COS, NJ_COS_CALL = 0x7883c0, 0x45b9ba
PLAYERTW, PLAYERMW, PLAYERPW = 0x3b42e10, 0x3b36dd0, 0x3b3cdf0
MILES_OBJECTS, MILES_MODELS, MILES_ACTION = 0x3aad124, 0x3a8b08c, 0x3c49d90

TASK, TW, MW = 0x22200000, 0x22200100, 0x22200200
P_ENTITY, P_MOTION, P_PLAYER = 0x22200300, 0x22200400, 0x22200500
ACTION, OBJ0, OBJ1 = 0x22200600, 0x22200700, 0x22200740
MODEL2, MODEL3, MODEL4 = 0x22201000, 0x22201040, 0x22201080
POINTS2, POINTS3, POINTS4 = 0x22201100, 0x22201200, 0x22201300
ACTION_TABLE, OBJECT_TABLE, MODEL_TABLE = 0x22201400, 0x22201500, 0x22201600
SCRATCH, STACK = 0x22202000, 0x22206000
COUNT = 16

# Input word layout (mirrors tests/probes/native_miles_jiggle_probe.cpp).
(VERTICAL_SPEED, SPEED_X, SPEED_Y, SPEED_Z, COSINE, INITIAL_PHASE, CONTROL) = range(7)
# Output word layout (the probe's Output enum).
(OUT_ANGLE, OUT_VERTICAL_SPEED, OUT_PHASE, OUT_COSINE_ANGLE, OUT_FLAGS, OUT_STATUS) = range(6)


def fword(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]


def ffloat(word):
    return struct.unpack('<f', struct.pack('<I', word & 0xffffffff))[0]


def sha(blob):
    return hashlib.sha256(blob).hexdigest()


class Source:
    def __init__(self, image):
        assert image.sha256 == SOURCE_SHA and uc.__version__ == '2.1.4'
        machine = self.machine = uc.Uc(uc.UC_ARCH_X86, uc.UC_MODE_32)
        for section in image.sections:
            if section['name'] not in ('.text', '.rdata', '.data'):
                continue
            address = image.base + section['rva']
            size = (max(section['raw_size'], section['virtual_size']) + 4095) & ~4095
            machine.mem_map(address, size, uc.UC_PROT_ALL)
            machine.mem_write(address, image.slice(section['file_offset'], section['raw_size']))
        machine.mem_map(0x22200000, 0x8000, uc.UC_PROT_ALL)
        # njCos loads the case value; its own implementation is judged elsewhere.
        machine.mem_write(NJ_COS, bytes([0xd9, 0x05]) + struct.pack('<I', SCRATCH) + bytes([0xc3]))
        # Pseudo models: the source reads only the point pointer and count.
        for model, points in ((MODEL2, POINTS2), (MODEL3, POINTS3), (MODEL4, POINTS4)):
            machine.mem_write(model, struct.pack('<III', points, 0, COUNT))
        machine.mem_write(OBJECT_TABLE, struct.pack('<II', OBJ0, OBJ1))
        machine.mem_write(MODEL_TABLE,
                          struct.pack('<IIIII', 0, 0, MODEL2, MODEL3, MODEL4))
        machine.mem_write(MILES_OBJECTS, struct.pack('<I', OBJECT_TABLE))
        machine.mem_write(MILES_MODELS, struct.pack('<I', MODEL_TABLE))
        machine.mem_write(MILES_ACTION, struct.pack('<I', ACTION))
        machine.mem_write(PLAYERTW, struct.pack('<I', P_ENTITY))
        machine.mem_write(PLAYERMW, struct.pack('<I', P_MOTION))
        machine.mem_write(PLAYERPW, struct.pack('<I', P_PLAYER))
        self.cosine_angle = 0
        machine.hook_add(uc.UC_HOOK_CODE, self.instruction)

    def instruction(self, machine, address, size, user):
        if address == NJ_COS_CALL:
            self.cosine_angle = machine.reg_read(UC_X86_REG_ECX)
            machine.mem_write(SCRATCH, struct.pack('<I', self.cosine))

    def run(self, words, control_word, second_object):
        machine = self.machine
        self.cosine = words[COSINE]
        self.cosine_angle = 0
        task = bytearray(0x40)
        struct.pack_into('<II', task, 0x20, TW, MW)
        machine.mem_write(TASK, bytes(task))
        tw = bytearray(0x40)
        tw[0] = 1
        tw[8] = 0
        struct.pack_into('<I', tw, 0x1c, 0x11223344)
        machine.mem_write(TW, bytes(tw))
        work = bytearray(0x40)
        struct.pack_into('<I', work, 0x08, words[VERTICAL_SPEED])
        struct.pack_into('<I', work, 0x30, words[INITIAL_PHASE])
        machine.mem_write(MW, bytes(work))
        motion = bytearray(0x40)
        struct.pack_into('<III', motion, 0x04, words[SPEED_X], words[SPEED_Y], words[SPEED_Z])
        machine.mem_write(P_MOTION, bytes(motion))
        machine.mem_write(P_ENTITY, bytes(0x40))
        player = bytearray(0x140)
        struct.pack_into('<H', player, 0x124, 0)
        machine.mem_write(P_PLAYER, bytes(player))
        machine.mem_write(ACTION, struct.pack('<II', OBJ1 if second_object else OBJ0, 0))
        machine.mem_write(STACK, struct.pack('<II', STOP, TASK))
        machine.reg_write(UC_X86_REG_ESP, STACK)
        machine.reg_write(UC_X86_REG_FPCW, control_word)
        machine.reg_write(UC_X86_REG_FPSW, 0)
        machine.reg_write(UC_X86_REG_FPTAG, 0xffff)
        machine.emu_start(ENTRY, STOP, count=200000)
        assert machine.reg_read(UC_X86_REG_EIP) == STOP, hex(machine.reg_read(UC_X86_REG_EIP))
        work_out = machine.mem_read(MW, 0x34)
        tw_out = machine.mem_read(TW, 0x20)
        result = [struct.unpack_from('<I', tw_out, 0x1c)[0],
                  struct.unpack_from('<I', work_out, 0x08)[0],
                  struct.unpack_from('<I', work_out, 0x30)[0],
                  self.cosine_angle & 0xffffffff]
        result.append(machine.reg_read(UC_X86_REG_FPSW) & 0x3f)
        return result


def case(words, second, control=0x007f):
    return words + [control, second]


def curated():
    cases = []
    for vertical in (0.0, 0.19, 0.2, 0.21, -0.19, -0.2, -0.21, 1.0, -1.0, 4.0, -4.0):
        for speed in ((0.0, 0.0, 0.0), (0.1, 0.0, 0.0), (0.0, 0.1, 0.0),
                      (0.0, 0.0, 0.1), (0.5, 0.5, 0.5), (-0.5, 0.3, -0.2)):
            for second in (False, True):
                cases.append(case([fword(vertical), fword(speed[0]), fword(speed[1]),
                                   fword(speed[2]), fword(0.7), 0x1234], second))
    for raw in (0x7f800000, 0xff800000, 0x7fc12345, 0xffc12345, 0x80000000,
                0x00000001, 0x80000001, 0x3f800000):
        for slot in (0, 1, 2, 3, 4):
            words = [fword(0.3), fword(0.2), fword(0.2), fword(0.2), fword(0.5), 0x1234]
            words[slot] = raw
            cases.append(case(words, False))
    return cases


def generated(rng, count):
    cases = []
    for _ in range(count):
        cases.append(case([fword(rng.uniform(-1.5, 1.5)), fword(rng.uniform(-1.5, 1.5)),
                           fword(rng.uniform(-1.5, 1.5)), fword(rng.uniform(-1.5, 1.5)),
                           fword(rng.uniform(-1, 1)), rng.getrandbits(32)],
                          rng.getrandbits(1) == 1))
    return cases


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('exe', type=Path)
    parser.add_argument('native_library', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--seed', type=int, default=0x4A494747)
    parser.add_argument('--dev-cases', type=int, default=400)
    parser.add_argument('--holdout-cases', type=int, default=200)
    args = parser.parse_args()
    if uc.__version__ != '2.1.4':
        raise RuntimeError('Requires Unicorn 2.1.4')
    image = PEImage(args.exe)
    if image.sha256 != SOURCE_SHA:
        raise RuntimeError('Source image changed')
    source = Source(image)
    lib = ctypes.CDLL(str(args.native_library.resolve()))
    fn = lib.sadx_native_miles_jiggle
    fn.argtypes = [ctypes.POINTER(ctypes.c_uint32)] * 2
    fn.restype = ctypes.c_int

    rng = random.Random(args.seed)
    dev = curated() + generated(rng, args.dev_cases)
    holdout = generated(random.Random(args.seed ^ 0x5a5a5a5a), args.holdout_cases)

    def cohort(cases):
        output_mismatches = flag_mismatches = 0
        examples, flag_examples = [], []
        for index, words in enumerate(cases):
            expected = source.run(words[:6], words[6], words[7])
            out = (ctypes.c_uint32 * 6)()
            status = fn((ctypes.c_uint32 * 7)(words[0], words[1], words[2], words[3],
                                              words[4], words[5], words[6]), out)
            if status and not out[OUT_STATUS]:
                raise RuntimeError(f'probe failure case {index}')
            actual = list(out)
            if actual[:4] != expected[:4]:
                output_mismatches += 1
                if len(examples) < 5:
                    examples.append({'case': index, 'original': [hex(x) for x in expected[:4]],
                                     'native': [hex(x) for x in actual[:4]]})
            if actual[OUT_FLAGS] != expected[OUT_FLAGS]:
                flag_mismatches += 1
                if len(flag_examples) < 5:
                    flag_examples.append({'case': index, 'original': hex(expected[OUT_FLAGS]),
                                          'native': hex(actual[OUT_FLAGS])})
        return {'cases': len(cases), 'output_mismatches': output_mismatches,
                'flag_mismatches': flag_mismatches, 'examples': examples,
                'flag_examples': flag_examples}

    development = cohort(dev)
    holdout = cohort(holdout) if args.holdout_cases else None
    values_match = development['output_mismatches'] == 0 and (
        holdout is None or holdout['output_mismatches'] == 0)
    flags_match = development['flag_mismatches'] == 0 and (
        holdout is None or holdout['flag_mismatches'] == 0)
    report = {
        'profile': "Tails_Jiggle_Main speed magnitude, vertical-speed clamp, dead-zone damping, "
                   "phase advance and tail angle; the vertex deformation is not run",
        'source_sha256': image.sha256,
        'native_library_sha256': sha(args.native_library.read_bytes()),
        'source_function': {'entry': hex(ENTRY), 'end': hex(STOP),
                            'bytes_sha256': sha(image.read(ENTRY, STOP - ENTRY))},
        'seed': hex(args.seed),
        'development': development,
        'holdout': holdout,
        'values_match': values_match,
        'flag_mismatches': development['flag_mismatches'] + (
            holdout['flag_mismatches'] if holdout else 0),
        'passed': values_match and flags_match,
        'limits': [
            'The tail vertex deformation after 0x45b9df is not executed.',
            'njCos loads a case value; its own implementation is judged separately.',
            'njSqrt and the CRT _ftol are the pinned source callees, not scripted.',
            'The action-object source selection is exercised but not compared: both '
            'branches perform the same arithmetic.',
            'Unicorn 2.1.4 x87 flag behaviour is emulator-specific; values are the strict claim.',
        ],
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: report[key] for key in ('values_match', 'passed', 'development',
                                                    'holdout')}, indent=2))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    sys.exit(main())
