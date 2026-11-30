"""Development-only rendering of the pinned CharBubble group table.

Normal native builds use the checked-in C++ file and never invoke this emitter.
The source table at 0x9275a0 is five 216-byte groups; each group's first dword
is the character id and each 72-byte variant row holds the roll threshold at
+0x34. Only those consumed fields are rendered.
"""
import argparse
import struct
from pathlib import Path

from pe_image import PEImage
from extract import SOURCE_SHA256

TABLE = 0x9275a0
TABLE_BYTES = 0x438
GROUP_STRIDE = 216
VARIANT_STRIDE = 72
THRESHOLD_OFFSET = 0x34


def literal(word):
    value, = struct.unpack('<f', word)
    for precision in range(1, 10):
        text = format(value, f'.{precision}g')
        if struct.pack('<f', float(text)) == word:
            if '.' not in text and 'e' not in text:
                text += '.0'
            return text + 'F'
    raise ValueError('binary32 table value has no round-tripping decimal')


def render(image):
    if image.sha256 != SOURCE_SHA256:
        raise ValueError('pinned image identity mismatch')
    data = image.read(TABLE, TABLE_BYTES)
    lines = ['#include "player/char_bubble_table.hpp"', '', 'namespace sadx::char_bubble {',
             'namespace {', '// DATA: SONIC 0x9275a0 CharBubbleGroupTable',
             'constexpr Table kCharacterBubbleTable{{{']
    for group in range(5):
        base = group * GROUP_STRIDE
        character, = struct.unpack_from('<I', data, base)
        thresholds = [literal(data[base + variant * VARIANT_STRIDE + THRESHOLD_OFFSET:
                                  base + variant * VARIANT_STRIDE + THRESHOLD_OFFSET + 4])
                      for variant in range(3)]
        lines.append(f'    {{{character}U, {{{", ".join(thresholds)}}}}},')
    lines += ['}}};', '} // namespace', '', 'const Table &character_bubble_table() {',
              '    return kCharacterBubbleTable;', '}', '} // namespace sadx::char_bubble', '']
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--output', type=Path,
                        default=Path('src/player/char_bubble_table.cpp'))
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    source = render(PEImage(args.exe))
    if args.check:
        if args.output.read_text() != source:
            raise ValueError('maintained CharBubble table differs from pinned rendering')
        print('CharBubble table rendering: 5 groups and 15 roll thresholds match')
    else:
        args.output.write_text(source)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
