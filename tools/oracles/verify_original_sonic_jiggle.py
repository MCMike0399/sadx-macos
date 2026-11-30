"""Sonic_Jiggle_Main's arithmetic core against the pinned sonic.exe.

Unicorn runs 0x4937b0 from its normal entry to the first store after the three
rotation words (0x493a56). The camera-relative swing is skipped by scripting
njUnitVector to return zero; the trigonometric callees are patched to load a
case value, and the angle each one receives is recorded. The heading crossing,
spring damping, phase advance and the three rotation words are then compared with
the native `advance_jiggle`.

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
ENTRY, STOP = 0x4937b0, 0x493a56
CAMERA_CALL, CONVERT_CALL = 0x4c69f0, 0x43ec90
NJ_COS, NJ_SIN, NJ_UNIT = 0x7883c0, 0x788290, 0x418ac0
CALL_COS1, CALL_COS2, CALL_SIN = 0x4939ac, 0x493a13, 0x493a36
SONIC_MODELS_9, SONIC_MODELS_8 = 0x3c56b40, 0x3c56b44
ENTITY1, ENTITY2 = 0x3b42e10, 0x3b36dd0
CAMERA, MISSED = 0x3c5b32c, 0x3b1117c

OBJECT, TW, MW = 0x22200000, 0x22200100, 0x22200200
MODEL8, MODEL9 = 0x22200300, 0x22200400
POINTS8, POINTS9 = 0x22201000, 0x22202000
P_ENTITY, P_MOTION = 0x22203000, 0x22203100
E1_ARRAY, E2_ARRAY = 0x22204000, 0x22204040
STUB_FLDZ, STUB_FLOAD, SCRATCH, STACK = 0x22205000, 0x22205010, 0x22205100, 0x22206000
COUNT = 16

# Input word layout (mirrors tests/probes/native_sonic_jiggle_probe.cpp).
(ROLL_MOTION, SWING_MOTION, PITCH_PHASE, YAW_PHASE, ROLL_PHASE, VERTICAL_SPEED,
 ROLL_COS, YAW_COS, PITCH_SIN, CONTROL) = range(10)
# Output word layout (the probe's Output enum).
(OUT_ROLL_ANGLE, OUT_YAW_ANGLE, OUT_PITCH_ANGLE, OUT_RX, OUT_RY, OUT_RZ, OUT_ROLL_MOTION,
 OUT_SWING_MOTION, OUT_ROLL_PHASE, OUT_YAW_PHASE, OUT_PITCH_PHASE, OUT_FLAGS, OUT_STATUS) = range(13)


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
        # The trigonometric callees load the case value; the unit-vector test is
        # forced to report a zero magnitude so the camera swing is skipped.
        machine.mem_write(NJ_COS, bytes([0xd9, 0x05]) + struct.pack('<I', SCRATCH) + bytes([0xc3]))
        machine.mem_write(NJ_SIN, bytes([0xd9, 0x05]) + struct.pack('<I', SCRATCH) + bytes([0xc3]))
        machine.mem_write(NJ_UNIT, bytes([0xd9, 0xee, 0xc3]))
        machine.mem_write(STUB_FLDZ, bytes([0xd9, 0xee, 0xc3]))
        # Pseudo-model headers: only the point pointer and count are read.
        machine.mem_write(MODEL8, struct.pack('<III', POINTS8, 0, COUNT))
        machine.mem_write(MODEL9, struct.pack('<III', POINTS9, 0, COUNT))
        machine.mem_write(SONIC_MODELS_9, struct.pack('<I', MODEL9))
        machine.mem_write(SONIC_MODELS_8, struct.pack('<I', MODEL8))
        machine.mem_write(ENTITY1, struct.pack('<I', P_ENTITY))
        machine.mem_write(ENTITY2, struct.pack('<I', P_MOTION))
        machine.mem_write(CAMERA, struct.pack('<I', 0))
        machine.mem_write(MISSED, struct.pack('<I', 1))
        self.cos_calls = 0
        self.roll_angle = self.yaw_angle = self.pitch_angle = 0
        self.roll_cos = self.yaw_cos = self.pitch_sin = 0
        machine.hook_add(uc.UC_HOOK_CODE, self.instruction)

    def skip(self, machine):
        esp = machine.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', machine.mem_read(esp, 4))[0]
        machine.reg_write(UC_X86_REG_ESP, (esp + 4) & 0xffffffff)
        machine.reg_write(UC_X86_REG_EIP, ret)

    def instruction(self, machine, address, size, user):
        if address in (CAMERA_CALL, CONVERT_CALL):
            self.skip(machine)
        elif address == CALL_COS1:
            self.roll_angle = machine.reg_read(UC_X86_REG_ECX)
            machine.mem_write(SCRATCH, struct.pack('<I', self.roll_cos))
        elif address == CALL_COS2:
            self.yaw_angle = machine.reg_read(UC_X86_REG_ECX)
            machine.mem_write(SCRATCH, struct.pack('<I', self.yaw_cos))
        elif address == CALL_SIN:
            self.pitch_angle = machine.reg_read(UC_X86_REG_ECX)
            machine.mem_write(SCRATCH, struct.pack('<I', self.pitch_sin))

    def run(self, words, control_word):
        machine = self.machine
        self.roll_cos, self.yaw_cos, self.pitch_sin = words[ROLL_COS], words[YAW_COS], words[PITCH_SIN]
        self.roll_angle = self.yaw_angle = self.pitch_angle = 0
        object_block = bytearray(0x40)
        struct.pack_into('<II', object_block, 0x20, TW, MW)
        machine.mem_write(OBJECT, bytes(object_block))
        tw = bytearray(0x40)
        tw[0] = 1
        tw[8] = 0
        machine.mem_write(TW, bytes(tw))
        work = bytearray(0x40)
        struct.pack_into('<I', work, 0x08, words[ROLL_MOTION])
        struct.pack_into('<I', work, 0x0c, words[SWING_MOTION])
        struct.pack_into('<I', work, 0x28, words[PITCH_PHASE])
        struct.pack_into('<I', work, 0x2c, words[YAW_PHASE])
        struct.pack_into('<I', work, 0x30, words[ROLL_PHASE])
        machine.mem_write(MW, bytes(work))
        machine.mem_write(P_ENTITY, bytes(0x40))
        motion = bytearray(0x40)
        struct.pack_into('<I', motion, 0x08, words[VERTICAL_SPEED])
        machine.mem_write(P_MOTION, bytes(motion))
        machine.mem_write(STACK, struct.pack('<II', STOP, OBJECT))
        machine.reg_write(UC_X86_REG_ESP, STACK)
        machine.reg_write(UC_X86_REG_FPCW, control_word)
        machine.reg_write(UC_X86_REG_FPSW, 0)
        machine.reg_write(UC_X86_REG_FPTAG, 0xffff)
        machine.emu_start(ENTRY, STOP, count=200000)
        assert machine.reg_read(UC_X86_REG_EIP) == STOP, hex(machine.reg_read(UC_X86_REG_EIP))
        work_out = machine.mem_read(MW, 0x34)
        tw_out = machine.mem_read(TW, 0x20)
        result = [self.roll_angle & 0xffffffff, self.yaw_angle & 0xffffffff,
                  self.pitch_angle & 0xffffffff]
        result += list(struct.unpack_from('<3I', tw_out, 0x14))
        result += [struct.unpack_from('<I', work_out, offset)[0]
                   for offset in (0x08, 0x0c, 0x30, 0x2c, 0x28)]
        result.append(machine.reg_read(UC_X86_REG_FPSW) & 0x3f)
        return result


def case(words, control=0x007f):
    return words + [control]


def curated():
    cases = []
    for roll in (0.0, 0.19, 0.2, 0.21, -0.19, -0.2, -0.21, 1.0, -1.0):
        for swing in (0.0, 0.2, 0.25, -0.2, -0.3):
            for speed in (0.0, 0.15, 0.2, 0.35, -0.2, -0.5):
                cases.append(case([fword(roll), fword(swing), 0x1234, 0x2000, 0x3000,
                                   fword(speed), fword(0.7), fword(-0.4), fword(0.9)]))
    for raw in (0x7f800000, 0xff800000, 0x7fc12345, 0xffc12345, 0x80000000,
                0x00000001, 0x80000001, 0x3f800000):
        cases.append(case([raw, fword(0.3), 0x0, 0x400, 0x800, fword(0.1), fword(0.5),
                           fword(0.5), fword(0.5)]))
        cases.append(case([fword(0.3), raw, 0x0, 0x400, 0x800, fword(0.1), fword(0.5),
                           fword(0.5), fword(0.5)]))
        cases.append(case([fword(0.3), fword(0.3), 0x0, 0x400, 0x800, raw, fword(0.5),
                           fword(0.5), fword(0.5)]))
    return cases


def generated(rng, count):
    cases = []
    for _ in range(count):
        cases.append(case([fword(rng.uniform(-1.5, 1.5)), fword(rng.uniform(-1.5, 1.5)),
                           rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32),
                           fword(rng.uniform(-1.5, 1.5)), fword(rng.uniform(-1, 1)),
                           fword(rng.uniform(-1, 1)), fword(rng.uniform(-1, 1))]))
    return cases


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('exe', type=Path)
    parser.add_argument('native_library', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--seed', type=int, default=0x534A4947)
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
    fn = lib.sadx_native_sonic_jiggle
    fn.argtypes = [ctypes.POINTER(ctypes.c_uint32)] * 2
    fn.restype = ctypes.c_int

    rng = random.Random(args.seed)
    dev = curated() + generated(rng, args.dev_cases)
    holdout = generated(random.Random(args.seed ^ 0x5a5a5a5a), args.holdout_cases)

    def cohort(cases):
        output_mismatches = flag_mismatches = 0
        examples, flag_examples = [], []
        for index, words in enumerate(cases):
            expected = source.run(words, words[CONTROL])
            out = (ctypes.c_uint32 * 13)()
            status = fn((ctypes.c_uint32 * 10)(*words), out)
            if status and not out[OUT_STATUS]:
                raise RuntimeError(f'probe failure case {index}')
            actual = list(out)
            if actual[:11] != expected[:11]:
                output_mismatches += 1
                if len(examples) < 5:
                    examples.append({'case': index, 'original': [hex(x) for x in expected],
                                     'native': [hex(x) for x in actual]})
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
        'profile': "Sonic_Jiggle_Main heading clamp, spring damping, phase advance and "
                   "rotation words; the camera swing and vertex deformation are scripted",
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
            'The camera-relative swing is skipped by scripting njUnitVector to a zero magnitude.',
            'njSin/njCos load a case value; their own implementation is judged separately.',
            'The vertex-deformation passes and the SONIC_OBJECTS slot 49 model swap are not run.',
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
