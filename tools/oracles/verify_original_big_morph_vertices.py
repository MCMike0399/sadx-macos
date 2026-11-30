"""BigMorphVertices 0x4385b0 against the pinned sonic.exe.

Unicorn runs the source body from its normal entry to the return. The native
`big_morph_vertices` blends the same old/new binary32 arrays with the same x87
control word. Every output word and the sticky status flags are compared. The
development cohort includes the curated cases; the holdout cohort is generated
from its own seed without them. Use --holdout-cases 0 while iterating.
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
from unicorn.x86_const import (UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                               UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'lib'))
from pe_image import PEImage

SOURCE_SHA = '6b0937caa0151287c182fcd8cd02b89ea464bd33a13a081c1220fa791f24cd74'
ENTRY, END = 0x4385b0, 0x4387b0
STOP = 0x22400000
OLD, NEW, OUT = 0x22200000, 0x22201000, 0x22202000
STACK = 0x22203000 + 0x800
MAX_VERTICES = 64
COMPONENTS = 3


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
        machine.mem_map(0x22200000, 0x10000, uc.UC_PROT_ALL)
        machine.mem_map(0x22400000, 0x1000, uc.UC_PROT_ALL)

    def run(self, amount, count, control, old_words, new_words):
        machine = self.machine
        words = count * COMPONENTS
        machine.mem_write(OLD, struct.pack('<' + 'I' * words, *old_words))
        machine.mem_write(NEW, struct.pack('<' + 'I' * words, *new_words))
        machine.mem_write(OUT, b'\xa5' * (words * 4))
        machine.mem_write(STACK, struct.pack('<6I', STOP, OLD, NEW, OUT, amount, count))
        machine.reg_write(UC_X86_REG_ESP, STACK)
        machine.reg_write(UC_X86_REG_FPCW, control)
        machine.reg_write(UC_X86_REG_FPSW, 0)
        machine.reg_write(UC_X86_REG_FPTAG, 0xffff)
        machine.emu_start(ENTRY, STOP, count=100000)
        if machine.reg_read(UC_X86_REG_EIP) != STOP:
            raise RuntimeError(f'return address differs: {machine.reg_read(UC_X86_REG_EIP):#x}')
        if machine.reg_read(UC_X86_REG_ESP) != STACK + 4:
            raise RuntimeError('stack depth differs')
        result = list(struct.unpack('<' + 'I' * words, machine.mem_read(OUT, words * 4)))
        return result, machine.reg_read(UC_X86_REG_FPSW) & 0x3f


SPECIALS = [0x00000000, 0x80000000, 0x3f800000, 0xbf800000, 0x7f800000, 0xff800000,
            0x7fc12345, 0xffc12345, 0x00000001, 0x80000001, 0x7f7fffff, 0x00800000,
            0x3dcccccd, 0xbf000000]


def case(amount, count, old_words, new_words, control=0x007f):
    if isinstance(amount, float):
        amount = fword(amount)
    return {'amount': amount, 'count': count, 'control': control,
            'old': old_words, 'new': new_words}


def curated():
    cases = []
    amounts = [0.0, 0.25, 0.5, 0.75, 1.0, -0.5, 1.5, 0x7fc00000, 0x80000000]
    for amount in amounts:
        for count in (0, 1, 2, 3, 4, 5, 8):
            old = [fword(0.5)] * (count * COMPONENTS)
            new = [fword(0.75)] * (count * COMPONENTS)
            cases.append(case(amount, count, old, new))
    for amount in (0.0, 0.5, 1.0):
        for special in SPECIALS:
            for slot in range(6):
                old = [fword(0.25)] * 6
                new = [fword(0.5)] * 6
                (old if slot < 3 else new)[slot % 3] = special
                cases.append(case(fword(amount), 2, old, new))
    return cases


def generated(rng, count):
    cases = []
    for _ in range(count):
        vertices = rng.randrange(0, 17)
        amount = fword(rng.uniform(-2.0, 2.0))
        old, new = [], []
        for _ in range(vertices * COMPONENTS):
            if rng.randrange(0, 6) == 0:
                old.append(rng.choice(SPECIALS))
            else:
                old.append(fword(rng.uniform(-4.0, 4.0)))
            if rng.randrange(0, 6) == 0:
                new.append(rng.choice(SPECIALS))
            else:
                new.append(fword(rng.uniform(-4.0, 4.0)))
        cases.append(case(amount, vertices, old, new))
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('native_library', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--seed', type=int, default=0x4D4F5250)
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
    fn = lib.sadx_native_big_morph_vertices
    fn.argtypes = [ctypes.POINTER(ctypes.c_uint32)] * 2
    fn.restype = ctypes.c_int

    rng = random.Random(args.seed)
    dev = curated() + generated(rng, args.dev_cases)
    holdout = generated(random.Random(args.seed ^ 0x5a5a5a5a), args.holdout_cases)

    def cohort(cases):
        value_mismatches = flag_mismatches = 0
        examples, flag_examples = [], []
        for index, item in enumerate(cases):
            words = item['count'] * COMPONENTS
            expected, expected_flags = source.run(
                item['amount'], item['count'], item['control'], item['old'], item['new'])
            packed = [item['amount'], item['count'], item['control']] + item['old'] + item['new']
            output = (ctypes.c_uint32 * (MAX_VERTICES * COMPONENTS + 2))()
            status = fn((ctypes.c_uint32 * len(packed))(*packed), output)
            if not status or not output[words + 1]:
                raise RuntimeError(f'probe failure case {index}')
            actual = list(output[:words])
            if actual != expected:
                value_mismatches += 1
                if len(examples) < 5:
                    examples.append({'case': index, 'original': [hex(x) for x in expected],
                                     'native': [hex(x) for x in actual]})
            if output[words] != expected_flags:
                flag_mismatches += 1
                if len(flag_examples) < 5:
                    flag_examples.append({'case': index, 'original': hex(expected_flags),
                                          'native': hex(output[words])})
        return {'cases': len(cases), 'value_mismatches': value_mismatches,
                'flag_mismatches': flag_mismatches, 'examples': examples,
                'flag_examples': flag_examples}

    development = cohort(dev)
    holdout_result = cohort(holdout) if args.holdout_cases else None
    values_match = development['value_mismatches'] == 0 and (
        holdout_result is None or holdout_result['value_mismatches'] == 0)
    flags_match = development['flag_mismatches'] == 0 and (
        holdout_result is None or holdout_result['flag_mismatches'] == 0)
    report = {
        'profile': 'BigMorphVertices binary32 (1 - amount) * old + amount * new blend',
        'source_sha256': image.sha256,
        'native_library_sha256': sha(args.native_library.read_bytes()),
        'source_function': {'entry': hex(ENTRY), 'end': hex(END),
                            'bytes_sha256': sha(image.read(ENTRY, END - ENTRY))},
        'seed': hex(args.seed),
        'development': development,
        'holdout': holdout_result,
        'values_match': values_match,
        'flag_mismatches': development['flag_mismatches'] + (
            holdout_result['flag_mismatches'] if holdout_result else 0),
        'passed': values_match and flags_match,
        'limits': [
            'Unicorn 2.1.4 x87 flag behaviour is emulator-specific; values are the strict claim.',
            'The source unrolled four-vertex loop and the scalar tail share the same per-component '
            'expression; this oracle compares values and sticky flags, not instruction scheduling.',
            'Only the standalone blend is run; the object walk and the table frame are separate.',
        ],
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({key: report[key] for key in ('values_match', 'passed', 'development',
                                                    'holdout')}, indent=2))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    sys.exit(main())
