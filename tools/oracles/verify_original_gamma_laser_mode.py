"""Complete 4c3780 instructions versus the compiled Gamma laser-mode history.

Compares all 16 E102WK history words and all 16 NormalizedAnalogs words for
players 0..7 in both laser-mode branches. The complete original body executes
with no floating-point operations and no access failures.
"""
import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import random
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'lib'))
from pe_image import PEImage
import unicorn as uc
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

ENTRY, END = 0x4c3780, 0x4c386d
WORK, INPUT = 0x3c00000, 0x3b0e000
STACK, STOP = 0x11000800, 0x12000000
HISTORY = WORK + 0x1f4
ANALOGS = INPUT + 0x7a0
SOURCE_SHA = '6b0937caa0151287c182fcd8cd02b89ea464bd33a13a081c1220fa791f24cd74'


def packed(words):
    return struct.pack('<' + 'I' * len(words), *words)


class Source:
    def __init__(self, image):
        assert image.sha256 == SOURCE_SHA and uc.__version__ == '2.1.4'
        self.machine = m = uc.Uc(uc.UC_ARCH_X86, uc.UC_MODE_32)
        for page in (ENTRY & ~4095, WORK, INPUT & ~4095, STACK & ~4095, STOP):
            m.mem_map(page, 4096)
        m.mem_write(ENTRY, image.read(ENTRY, END - ENTRY))

    def run(self, case):
        m = self.machine
        m.mem_write(HISTORY, packed(case[2:18]))
        m.mem_write(ANALOGS, packed(case[18:34]))
        m.mem_write(STACK, packed([STOP, WORK, case[0], case[1]]))
        m.reg_write(UC_X86_REG_ESP, STACK)
        m.emu_start(ENTRY, STOP, count=200)
        assert m.reg_read(UC_X86_REG_EIP) == STOP
        return (list(struct.unpack('<16I', m.mem_read(HISTORY, 64))) +
                list(struct.unpack('<16I', m.mem_read(ANALOGS, 64))))


def fixtures(count, seed):
    rng = random.Random(seed)
    cases = []

    def add(player=0, mode=0, history=None, analogs=None):
        cases.append([player & 0xffffffff, mode & 1] +
                     (history or [rng.getrandbits(32) for _ in range(16)]) +
                     (analogs or [rng.getrandbits(32) for _ in range(16)]))

    for player in range(8):
        for mode in (0, 1):
            add(player=player, mode=mode)
    for mode in (0, 1):
        add(mode=mode, history=[0] * 16, analogs=[0] * 16)
        add(mode=mode, history=list(range(16)), analogs=list(range(16, 32)))
    for _ in range(count):
        add(player=rng.randrange(8), mode=rng.randrange(2))
    return cases


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe')
    parser.add_argument('probe')
    parser.add_argument('--output', default='build/oracles/gamma_laser_mode.json')
    parser.add_argument('--cases', type=int, default=512)
    parser.add_argument('--seed', type=lambda x: int(x, 0), default=0x4c3780)
    args = parser.parse_args()
    image = PEImage(args.exe)
    source = Source(image)
    library = ctypes.CDLL(str(Path(args.probe).resolve()))
    native = library.sadx_native_gamma_laser_mode
    native.argtypes = [ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32)]
    native.restype = ctypes.c_int
    failures, original_stream, native_stream = [], bytearray(), bytearray()
    cases = fixtures(args.cases, args.seed)
    for index, case in enumerate(cases):
        original = source.run(case)
        result = (ctypes.c_uint32 * 32)()
        assert native((ctypes.c_uint32 * len(case))(*case), result) == 1
        actual = list(result)
        original_stream.extend(packed(original))
        native_stream.extend(packed(actual))
        differences = [i for i, pair in enumerate(zip(original, actual)) if pair[0] != pair[1]]
        if differences:
            failures.append({'case_id': index, 'config': case[:2], 'words': differences,
                             'original': [original[i] for i in differences],
                             'native': [actual[i] for i in differences]})
    report = {'source_sha256': image.sha256,
              'source_ranges': {f'{ENTRY:#x}-{END:#x}':
                                hashlib.sha256(image.read(ENTRY, END - ENTRY)).hexdigest()},
              'cases': len(cases), 'mismatches': failures, 'mismatch_count': len(failures),
              'values_match': not failures, 'seed': args.seed,
              'original_sha256': hashlib.sha256(original_stream).hexdigest(),
              'native_sha256': hashlib.sha256(native_stream).hexdigest(),
              'limits': ['Complete original body; all history and NormalizedAnalogs words compared.',
                         'No FP arithmetic, so no flag partials.',
                         'Player indices are limited to the eight imported analog slots.']}
    destination = Path(args.output)
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ['cases', 'mismatch_count']}))
    return int(bool(failures))


if __name__ == '__main__':
    raise SystemExit(main())
