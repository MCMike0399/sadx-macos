"""Development-only rendering of the shared FACETBL table as exact typed rows.

Normal native builds use the checked-in C++ file and never invoke this emitter.
The source table at SONIC 0x91d010 is an array of pointers; each pointer names a
zero-terminated sequence of {nbFrame, faceNo} rows. The emitted table keeps every
terminating zero row so the recovered walk reads the source bytes unchanged.
"""
import argparse
from pathlib import Path
import struct

from pe_image import PEImage
from extract import SOURCE_SHA256

TABLE_ADDRESS = 0x91d010
SEQUENCE_COUNT = 31


def sequences(image):
    result = []
    for index in range(SEQUENCE_COUNT):
        pointer, = struct.unpack('<I', image.read(TABLE_ADDRESS + index * 4, 4))
        if not pointer:
            raise ValueError(f'null FACETBL sequence {index}')
        rows = []
        for offset in range(0, 128, 2):
            frames, next_face = image.read(pointer + offset, 2)
            rows.append((frames, next_face))
            if frames == 0:
                break
        else:
            raise ValueError(f'unterminated FACETBL sequence {index}')
        result.append(rows)
    return result


def render(image):
    if image.sha256 != SOURCE_SHA256:
        raise ValueError('pinned image identity mismatch')
    table = sequences(image)
    flat = [row for rows in table for row in rows]
    starts = []
    cursor = 0
    for rows in table:
        starts.append(cursor)
        cursor += len(rows)
    starts.append(cursor)
    lines = [
        '#include "player/face_table.hpp"',
        '#include <array>',
        '',
        'namespace sadx::face_table {',
        'namespace {',
        '// DATA: SONIC 0x91d010 FACETBL_Table',
        f'constexpr std::array<Row, {len(flat)}> kRows{{{{',
    ]
    for row in flat:
        lines.append(f'    Row{{{row[0]}, {row[1]}}},')
    lines += [
        '}};',
        '// NOTSA: first row of each source sequence; the last value is the end.',
        f'constexpr std::array<std::uint16_t, {len(starts)}> kSequenceStarts{{{{',
    ]
    for value in starts:
        lines.append(f'    {value},')
    lines += [
        '}};',
        '} // namespace',
        '',
        'Sequence sequence(std::uint16_t index) {',
        '    if (static_cast<std::size_t>(index) + 1 >= kSequenceStarts.size())',
        '        return {};',
        '    const auto first = kSequenceStarts[index];',
        '    const auto last = kSequenceStarts[index + 1];',
        '    return {kRows.data() + first, static_cast<std::size_t>(last - first)};',
        '}',
        '',
        'std::uint16_t table_count() { return static_cast<std::uint16_t>(kSequenceStarts.size() - 1); }',
        '} // namespace sadx::face_table',
        '',
    ]
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--output', type=Path, default=Path('src/player/face_table.cpp'))
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    source = render(PEImage(args.exe))
    if args.check:
        if args.output.read_text() != source:
            raise ValueError('maintained face table differs from pinned rendering')
        print('Face table rendering: 31 sequences match')
    else:
        args.output.write_text(source)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
