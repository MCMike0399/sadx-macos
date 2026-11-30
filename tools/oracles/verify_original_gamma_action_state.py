"""Complete 47fb90 instructions versus the compiled Gamma time-over transition.

Executes the original E102 time-over routine with its four callees scripted at
the exact call sites (EV_CheckCansel returns a fixture; KillHimP, dsStop_id and
dsPlay_oneshot are recorded and skipped). Compares the return value, the task
mode, the E102WK laser mode, playerwk+0x124 and the whole call trace.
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
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)

ENTRY, END = 0x47fb90, 0x47fc54
TASK, PLAYER, EXTRA = 0x11000000, 0x11001000, 0x11002000
GLOBALS = 0x3c53000
STACK, STOP = 0x11003000, 0x12000000
HUD, TIME_ZERO, EVENT_ENABLED = 0x3c53bf8, 0x3c53c42, 0x3c53b18
CALLS = {0x42fb00: 'cancel', 0x440cd0: 'kill', 0x424240: 'stop', 0x423d70: 'play'}
SOURCE_SHA = '6b0937caa0151287c182fcd8cd02b89ea464bd33a13a081c1220fa791f24cd74'


def packed(words):
    return struct.pack('<' + 'I' * len(words), *words)


class Source:
    def __init__(self, image):
        assert image.sha256 == SOURCE_SHA and uc.__version__ == '2.1.4'
        self.machine = m = uc.Uc(uc.UC_ARCH_X86, uc.UC_MODE_32)
        for page in (ENTRY & ~4095, TASK, PLAYER, EXTRA, GLOBALS, STACK & ~4095, STOP):
            m.mem_map(page, 4096)
        m.mem_write(ENTRY, image.read(ENTRY, END - ENTRY))
        # The four callees are scripted. Map their entries with a ret so the
        # call can fetch, then return from the entry hook without executing them.
        for address in CALLS:
            page = address & ~4095
            if page not in (ENTRY & ~4095, TASK, PLAYER, EXTRA, GLOBALS, STACK & ~4095, STOP):
                m.mem_map(page, 4096)
            m.mem_write(address, b'\xc3')
        self.trace = {}
        m.hook_add(uc.UC_HOOK_CODE, self.hook)

    def put(self, address, value, size):
        self.machine.mem_write(address, int(value & ((1 << (size * 8)) - 1)).to_bytes(size, 'little'))

    def get(self, address, size):
        return int.from_bytes(self.machine.mem_read(address, size), 'little')

    def hook(self, m, address, size, user):
        kind = CALLS.get(address)
        if kind is None:
            return
        trace = self.trace
        trace[kind + '_calls'] = trace.get(kind + '_calls', 0) + 1
        esp = m.reg_read(UC_X86_REG_ESP)
        return_address = self.get(esp, 4)
        argument = self.get(esp + 4, 4)
        if kind == 'cancel':
            m.reg_write(UC_X86_REG_EAX, trace['cancel_result'] & 0xffffffff)
        elif kind == 'kill':
            trace['kill_arg'] = argument
        elif kind == 'stop':
            trace['stop_arg'] = argument
        elif kind == 'play':
            trace['play_tone'] = argument
        # Return from the entry: pop the return address; cdecl arguments stay for
        # the caller's own add esp.
        m.reg_write(UC_X86_REG_ESP, esp + 4)
        m.reg_write(UC_X86_REG_EIP, return_address)

    def run(self, case):
        m = self.machine
        mode, task_id, player, hud, zero, cached, cancel, laser, beam, general, requested = case[:11]
        self.put(TASK + 0, mode, 1)
        self.put(TASK + 2, task_id, 1)
        self.put(TASK + 8, player, 1)
        self.put(PLAYER + 0x7c, EXTRA, 4)
        self.put(PLAYER + 0x124, requested, 2)
        self.put(EXTRA + 0, laser, 1)
        self.put(EXTRA + 5, beam, 1)
        self.put(EXTRA + 8, general, 2)
        self.put(HUD, hud, 1)
        self.put(TIME_ZERO, zero, 1)
        self.put(EVENT_ENABLED, cached, 1)
        self.put(STACK, STOP, 4)
        m.reg_write(UC_X86_REG_EBX, PLAYER)
        m.reg_write(UC_X86_REG_ESI, TASK)
        m.reg_write(UC_X86_REG_ESP, STACK)
        self.trace = {'cancel_result': cancel}
        m.emu_start(ENTRY, STOP, count=400)
        assert m.reg_read(UC_X86_REG_EIP) == STOP, hex(m.reg_read(UC_X86_REG_EIP))
        trace = self.trace
        return [m.reg_read(UC_X86_REG_EAX) & 0xffffffff, self.get(TASK, 1), self.get(EXTRA, 1),
                self.get(PLAYER + 0x124, 2), trace.get('cancel_calls', 0),
                trace.get('kill_calls', 0), trace.get('kill_arg', 0),
                trace.get('stop_calls', 0), trace.get('stop_arg', 0),
                trace.get('play_calls', 0), trace.get('play_tone', 0)]


def fixtures(count, seed, stop_token):
    rng = random.Random(seed)
    base = dict(mode=0x1f, task_id=1, player=2, hud=1, zero=1, cached=1, cancel=0,
                laser=3, beam=0, general=60, requested=0x1234)
    cases = []

    def add(**changes):
        case = dict(base)
        case.update(changes)
        cases.append(list(case.values()) + [stop_token])

    for value in (0, 1):
        add(hud=value)
        add(zero=value)
        add(cached=value)
    for value in (0x00, 0x1f, 0x20, 0x21, 0x30, 0x31, 0x32, 0x33, 0x3c, 0xff):
        add(mode=value)
    for value in (-128, -1, 0, 1, 127):
        add(beam=value)
    for value in (-32768, -1, 0, 59, 60, 61, 32767):
        add(general=value)
    for value in (-1, 0, 1, 2):
        add(cancel=value)
    for value in (0, 1, 2, 3, 4):
        add(task_id=value)
    for value in (0, 1, 2, 3, 4, 5):
        add(laser=value)
    for value in range(8):
        add(player=value)
    # A holdout shares the shape but not the random stream.
    for _ in range(count):
        if rng.random() < 0.5:
            add(mode=rng.choice((0x1f, 0x21, 0x20, 0x31, 0x33)),
                task_id=rng.choice((0, 1, 3)), player=rng.randrange(8),
                hud=rng.randrange(2), zero=rng.randrange(2), cached=rng.randrange(2),
                cancel=rng.choice((-1, 0, 1, 2)), laser=rng.randrange(6),
                beam=rng.choice((-128, -1, 0, 1, 127)),
                general=rng.choice((-32768, -1, 0, 59, 60, 61, 32767)),
                requested=rng.getrandbits(16))
        else:
            add(mode=rng.randrange(256), task_id=rng.randrange(256),
                player=rng.randrange(256), hud=rng.randrange(2), zero=rng.randrange(2),
                cached=rng.randrange(2), cancel=rng.getrandbits(32), laser=rng.randrange(256),
                beam=rng.randrange(-128, 128), general=rng.randrange(-32768, 32768),
                requested=rng.getrandbits(16))
    return cases


def compare(index, case, original, actual):
    differences = [i for i, (a, b) in enumerate(zip(original, actual)) if a != b]
    if not differences:
        return None
    return {'case_id': index, 'config': case[:11], 'words': differences,
            'original': [original[i] for i in differences],
            'native': [actual[i] for i in differences]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe')
    parser.add_argument('probe')
    parser.add_argument('--output', default='build/oracles/gamma_action_state.json')
    parser.add_argument('--cases', type=int, default=256)
    parser.add_argument('--seed', type=lambda x: int(x, 0), default=0x47fb90)
    args = parser.parse_args()
    image = PEImage(args.exe)
    source = Source(image)
    library = ctypes.CDLL(str(Path(args.probe).resolve()))
    native = library.sadx_native_gamma_action_state
    native.argtypes = [ctypes.POINTER(ctypes.c_uint32), ctypes.POINTER(ctypes.c_uint32)]
    native.restype = ctypes.c_int
    failures, original_stream, native_stream = [], bytearray(), bytearray()
    cases = fixtures(args.cases, args.seed, TASK)
    for index, case in enumerate(cases):
        original = source.run(case)
        result = (ctypes.c_uint32 * 11)()
        assert native((ctypes.c_uint32 * len(case))(*case), result) == 1
        actual = list(result)
        original_stream.extend(packed(original))
        native_stream.extend(packed(actual))
        mismatch = compare(index, case, original, actual)
        if mismatch:
            failures.append(mismatch)
    report = {'source_sha256': image.sha256,
              'source_ranges': {f'{ENTRY:#x}-{END:#x}':
                                hashlib.sha256(image.read(ENTRY, END - ENTRY)).hexdigest()},
              'cases': len(cases), 'mismatches': failures, 'mismatch_count': len(failures),
              'values_match': not failures, 'seed': args.seed,
              'original_sha256': hashlib.sha256(original_stream).hexdigest(),
              'native_sha256': hashlib.sha256(native_stream).hexdigest(),
              'limits': ['Complete original body; the four callees are scripted at the call sites.',
                         'Compared words: return, task mode, E102WK laser mode, playerwk+0x124, call trace.',
                         'KillHimP, dsStop_id and dsPlay_oneshot side effects are not emulated; only their arguments and order are compared.',
                         'No floating-point operations, so no flag partials.']}
    destination = Path(args.output)
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ['cases', 'mismatch_count']}))
    return int(bool(failures))


if __name__ == '__main__':
    raise SystemExit(main())
