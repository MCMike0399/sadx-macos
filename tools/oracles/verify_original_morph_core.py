"""MorphPoints 0x439f20 and CalculateVertexNormals 0x4390f0 versus native source.

Each case builds one logical NJS_MODEL_SADX scene: an original 32-bit pointer
layout under Unicorn and the native probe's serialized arrays. MorphPoints runs
the full point blend, meshset face-normal refresh and vertex-normal average;
CalculateVertexNormals runs only the vertex-normal average over supplied face
normals. Values are compared as binary32 words. Unicorn 2.1.4 raises no SSE
exception flags, so flag differences stay separate from value differences.
"""
import argparse
import ctypes
import hashlib
import json
import pathlib
import random
import struct

import unicorn
from unicorn import UC_PROT_EXEC, UC_PROT_READ, UC_PROT_WRITE
from unicorn.x86_const import (
    UC_X86_REG_ESP,
    UC_X86_REG_FPCW,
    UC_X86_REG_FPTAG,
    UC_X86_REG_FPSW,
)

from pe_image import PEImage
from extract import SOURCE_SHA256

CODE = 0x10000000
STOP = CODE + 0x1F000
STACK = 0x1100F000
FIX = 0x13000000
FIX_SIZE = 0x40000
MORPH_POINTS = 0x439F20
CALCULATE_VERTEX_NORMALS = 0x4390F0


def bits(value):
    return struct.unpack("<I", struct.pack("<f", value))[0]


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Original:
    def __init__(self, image, control_word):
        self.machine = unicorn.Uc(unicorn.UC_ARCH_X86, unicorn.UC_MODE_32)
        for section in image.sections:
            if section["name"] not in (".text", ".rdata"):
                continue
            size = (section["raw_size"] + 4095) & ~4095
            address = image.base + section["rva"]
            self.machine.mem_map(address, size, UC_PROT_READ | UC_PROT_WRITE)
            self.machine.mem_write(address, image.slice(section["file_offset"], section["raw_size"]))
            self.machine.mem_protect(
                address,
                size,
                UC_PROT_READ | (UC_PROT_EXEC if section["name"] == ".text" else 0),
            )
        self.machine.mem_map(CODE, 0x20000, UC_PROT_READ | UC_PROT_WRITE | UC_PROT_EXEC)
        self.machine.mem_map(STACK - 0x10000, 0x20000, UC_PROT_READ | UC_PROT_WRITE)
        self.machine.mem_map(FIX, FIX_SIZE, UC_PROT_READ | UC_PROT_WRITE)
        self.control_word = control_word
        self.next_wrapper = CODE

    def write_model(self, at, points, normals, meshset_records, meshset_tables):
        self.machine.mem_write(at, bytes(0x2C))
        self.machine.mem_write(at + 0, struct.pack("<I", points))
        self.machine.mem_write(at + 4, struct.pack("<I", normals))
        self.machine.mem_write(at + 8, struct.pack("<i", self.vertex_count))
        if meshset_records:
            self.machine.mem_write(at + 0x0C, struct.pack("<I", meshset_tables))
            self.machine.mem_write(at + 0x14, struct.pack("<H", self.meshset_count))

    def place(self, fixture):
        cursor = FIX
        self.vertex_count = fixture["count"]
        count = fixture["count"]
        self.meshset_count = len(fixture["meshsets"])

        def allocate(payload, align=4):
            nonlocal cursor
            cursor = (cursor + align - 1) & ~(align - 1)
            at = cursor
            self.machine.mem_write(at, payload)
            cursor += len(payload)
            return at

        def points_array(values):
            return allocate(b"".join(struct.pack("<I", bits(v)) for v in values))

        a_points = points_array(fixture["a_points"])
        b_points = points_array(fixture["b_points"])
        dest_points = points_array(fixture["dest_points"])
        dest_normals = points_array(fixture["dest_normals"])
        meshset_pointer_array = allocate(bytes(28 * self.meshset_count))
        self.face_arrays = []
        for index, meshset in enumerate(fixture["meshsets"]):
            indices = allocate(
                b"".join(struct.pack("<H", v & 0xFFFF) for v in meshset["indices"]), align=2
            )
            face_normals = points_array(meshset["face_normals"])
            self.face_arrays.append((face_normals, len(meshset["face_normals"])))
            record = bytearray(28)
            struct.pack_into("<HH", record, 0, meshset["topology"] << 14, meshset["primitive_count"])
            struct.pack_into("<II", record, 4, indices, 0)
            struct.pack_into("<I", record, 0x0C, face_normals)
            struct.pack_into("<I", record, 0x18, 0)
            self.machine.mem_write(meshset_pointer_array + index * 28, bytes(record))
        a_model = allocate(bytes(0x2C))
        b_model = allocate(bytes(0x2C))
        dest_model = allocate(bytes(0x2C))
        self.write_model(a_model, a_points, 0, False, 0)
        self.write_model(b_model, b_points, 0, False, 0)
        self.write_model(dest_model, dest_points, dest_normals, True, meshset_pointer_array)
        self.dest_model = dest_model
        self.dest_points = dest_points
        self.dest_normals = dest_normals
        return a_model, b_model, dest_model

    def call(self, target, arguments):
        code = b""
        for value in reversed(arguments):
            code += b"\x68" + struct.pack("<I", value & 0xFFFFFFFF)
        call_site = self.next_wrapper
        self.next_wrapper += 0x40
        if self.next_wrapper >= STOP:
            raise RuntimeError("morph wrapper space exhausted")
        relative = target - (call_site + len(code) + 5)
        code += b"\xe8" + struct.pack("<i", relative)
        code += b"\x83\xc4" + bytes([4 * len(arguments)])
        code += b"\xc3"
        self.machine.mem_write(call_site, code)
        self.machine.mem_write(STACK, struct.pack("<I", STOP))
        self.machine.reg_write(UC_X86_REG_ESP, STACK)
        self.machine.reg_write(UC_X86_REG_FPCW, self.control_word)
        self.machine.reg_write(UC_X86_REG_FPSW, 0)
        self.machine.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        self.machine.emu_start(call_site, STOP, count=200000)
        if self.machine.reg_read(UC_X86_REG_ESP) != STACK + 4:
            raise RuntimeError("original morph ABI did not return")


def serialize(fixture):
    out = bytearray()
    out += struct.pack("<I", fixture["count"])
    out += struct.pack("<I", fixture["count"])
    out += struct.pack("<I", fixture["count"])
    out += struct.pack("<I", len(fixture["meshsets"]))
    out += struct.pack("<I", bits(fixture["factor"]))
    for key in ("a_points", "b_points", "dest_points", "dest_normals"):
        out += struct.pack("<I", len(fixture[key]))
    for key in ("a_points", "b_points", "dest_points", "dest_normals"):
        out += b"".join(struct.pack("<I", bits(v)) for v in fixture[key])
    for meshset in fixture["meshsets"]:
        out += struct.pack("<HH", meshset["topology"], meshset["primitive_count"])
        out += struct.pack("<I", len(meshset["indices"]))
        out += b"".join(struct.pack("<H", v & 0xFFFF) for v in meshset["indices"])
        out += struct.pack("<I", len(meshset["face_normals"]) // 3)
        out += b"".join(struct.pack("<I", bits(v)) for v in meshset["face_normals"])
    return bytes(out)


def make_fixture(rng, count, factor, degenerate=False):
    def points():
        return [rng.uniform(-5.0, 5.0) for _ in range(count * 3)]

    triangles = []
    for start in range(0, count - 2, 2):
        triangles.append((start, start + 1, start + 2))
    if not triangles:
        triangles.append((0, 0, 0))
    triangles.append((count - 1, count - 2, 0))
    tri_indices = [value for triangle in triangles for value in triangle]
    quad_indices = [0, 1 % count, 2 % count, 3 % count, 3 % count, 4 % count, 5 % count,
                    (count - 1) % count]
    cap_a_size = min(6, count)
    cap_b_size = min(4, count)
    cap_indices = [cap_a_size | 0x8000] + list(range(cap_a_size))
    cap_indices += [cap_b_size] + list(range(cap_b_size))
    meshsets = [
        {"topology": 0, "primitive_count": len(triangles), "indices": tri_indices,
         "face_normals": [rng.uniform(-1, 1) for _ in range(len(triangles) * 3)]},
        {"topology": 1, "primitive_count": 2, "indices": quad_indices,
         "face_normals": [rng.uniform(-1, 1) for _ in range(2 * 3)]},
        {"topology": 3, "primitive_count": 2, "indices": cap_indices,
         "face_normals": [rng.uniform(-1, 1) for _ in range(max(cap_a_size - 2, cap_b_size - 2) * 3)]},
    ]
    dest_points = points()
    if degenerate:
        dest_points[0] = dest_points[3] = dest_points[6] = 0.0
        dest_points[1] = dest_points[4] = dest_points[7] = 0.0
        dest_points[2] = dest_points[5] = dest_points[8] = 0.0
    return {
        "count": count,
        "factor": factor,
        "a_points": points(),
        "b_points": points(),
        "dest_points": dest_points,
        "dest_normals": points(),
        "meshsets": meshsets,
    }


def development_cases():
    rng = random.Random(0x439F204390F0)
    cases = []
    for factor in (0.0, 0.25, 0.5, 0.75, 1.0, -0.5, 1.5):
        for count in (6, 8, 12):
            cases.append(make_fixture(rng, count, factor))
    for _ in range(120):
        cases.append(make_fixture(rng, rng.choice((6, 8, 12, 16)), rng.uniform(-0.5, 1.5)))
    cases.append(make_fixture(rng, 8, 0.5, degenerate=True))
    cases.append(make_fixture(rng, 6, 1.0, degenerate=True))
    return cases


def holdout_cases():
    rng = random.Random(0x0BADF00D)
    cases = []
    for _ in range(80):
        cases.append(make_fixture(rng, rng.choice((6, 8, 12, 16)), rng.uniform(-1.0, 2.0)))
    cases.append(make_fixture(rng, 8, 0.5, degenerate=True))
    return cases


def run_native(library, entry, blob, cw):
    buffer = (ctypes.c_ubyte * len(blob)).from_buffer_copy(blob)
    # A generous fixed result buffer; the oracle knows the logical size.
    out = (ctypes.c_uint32 * 65536)()
    status = entry(buffer, len(blob), cw, out, 65536)
    return status, list(out)


def compare(original, fixture, native_words):
    count = fixture["count"]
    dest_points = []
    for index in range(count * 3):
        dest_points.append(struct.unpack("<I", original.machine.mem_read(
            original.dest_points + index * 4, 4))[0])
    dest_normals = []
    for index in range(count * 3):
        dest_normals.append(struct.unpack("<I", original.machine.mem_read(
            original.dest_normals + index * 4, 4))[0])
    face_words = []
    for pointer, words in original.face_arrays:
        for index in range(words):
            face_words.append(struct.unpack("<I", original.machine.mem_read(pointer + index * 4, 4))[0])
    expected = dest_points + dest_normals + face_words
    return native_words[: len(expected)], expected


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("exe", type=pathlib.Path)
    parser.add_argument("native_library", type=pathlib.Path)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    args = parser.parse_args()
    if unicorn.__version__ != "2.1.4":
        raise RuntimeError("Pinned Unicorn 2.1.4 required")
    image = PEImage(args.exe)
    if image.sha256 != SOURCE_SHA256:
        raise RuntimeError("Source identity mismatch")
    library = ctypes.CDLL(str(args.native_library.resolve()))
    morph = library.sadx_native_morph_points
    normals = library.sadx_native_calculate_vertex_normals
    for entry in (morph, normals):
        entry.argtypes = [
            ctypes.POINTER(ctypes.c_ubyte),
            ctypes.c_size_t,
            ctypes.c_uint16,
            ctypes.POINTER(ctypes.c_uint32),
            ctypes.c_size_t,
        ]
        entry.restype = ctypes.c_int

    report = {
        "profile": "MorphPoints 0x439f20 and CalculateVertexNormals 0x4390f0; explicit fixtures, no overlays",
        "source_sha256": image.sha256,
        "native_library_sha256": sha(args.native_library.read_bytes()),
        "control_word": 0x007F,
        "by_entry": [],
        "limits": [
            "Explicit model fixtures, not imported or startup execution",
            "Unicorn 2.1.4 raises no SSE exception flags; FP status is not compared",
            "Meshset face-normal arrays are sized to the source per-cap write width",
        ],
    }
    entries = [
        ("morph_points", MORPH_POINTS, morph),
        ("calculate_vertex_normals", CALCULATE_VERTEX_NORMALS, normals),
    ]
    total_failures = 0
    for label, address, entry in entries:
        original = Original(image, 0x007F)
        item = {"entry": label, "address": hex(address), "cases": 0, "value_mismatches": 0,
                "flag_mismatches": 0, "examples": []}
        for fixture in development_cases():
            a, b, dest = original.place(fixture)
            if label == "morph_points":
                original.call(address, [a, b, dest, bits(fixture["factor"])])
            else:
                original.call(address, [dest])
            status, words = run_native(library, entry, serialize(fixture), 0x007F)
            if status:
                raise RuntimeError(f"native {label} rejected a case: {status}")
            actual, expected = compare(original, fixture, words)
            item["cases"] += 1
            if actual != expected:
                item["value_mismatches"] += 1
                if len(item["examples"]) < 5:
                    item["examples"].append({
                        "factor": fixture["factor"],
                        "count": fixture["count"],
                        "first_expected": [hex(v) for v in expected[:6]],
                        "first_native": [hex(v) for v in actual[:6]],
                    })
        report["by_entry"].append(item)
        total_failures += item["value_mismatches"]
    report["values_match"] = total_failures == 0
    report["passed"] = report["values_match"]
    # Holdout: one final run over cases not used during iteration.
    holdout = {"cases": 0, "value_mismatches": 0}
    for label, address, entry in entries:
        original = Original(image, 0x007F)
        for fixture in holdout_cases():
            a, b, dest = original.place(fixture)
            if label == "morph_points":
                original.call(address, [a, b, dest, bits(fixture["factor"])])
            else:
                original.call(address, [dest])
            status, words = run_native(library, entry, serialize(fixture), 0x007F)
            if status:
                raise RuntimeError(f"native holdout {label} rejected a case: {status}")
            actual, expected = compare(original, fixture, words)
            holdout["cases"] += 1
            if actual != expected:
                holdout["value_mismatches"] += 1
    report["holdout"] = holdout
    report["passed"] = report["values_match"] and holdout["value_mismatches"] == 0
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    for item in report["by_entry"]:
        print(json.dumps(item), flush=True)
    print(json.dumps({"holdout": holdout}), flush=True)
    return int(not report["passed"])


if __name__ == "__main__":
    raise SystemExit(main())
