#!/usr/bin/env python3
"""p3_dbg_asm_check.py — verify the assembler-side DWARF records (task L3-DBG2-ASM).

For every hand-written assembly in tests/dbg_asm/ the script:
  1. assembles it to an object file with `c23cc -c` (`err-*` files must FAIL to
     assemble: they carry a malformed `.dbg_*` record and the file name names it),
  2. checks with `readelf -S` that `.debug_info`, `.debug_abbrev` and
     `.debug_str` are present and that `readelf --debug-dump=info` parses the
     object without abbreviation-table complaints,
  3. checks per-file expectations: every DIE kind the file declares
     (base/pointer/qualified/typedef/struct/union/array/enum/subroutine types,
     variables, formal parameters, subprograms) must appear with the expected
     names and attributes.

Exit status 0 = all checks passed; 1 = at least one failure (details on stdout).
"""

import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CC = ROOT / ".lake" / "build" / "bin" / "c23cc"
TESTS = ROOT / "tests" / "dbg_asm"
OUT = ROOT / "build" / "p3-dbg-asm"

failures = []


def check(tid, ok, what):
    if not ok:
        failures.append({"test": tid, "problem": what})


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


# per-file expectations: each entry is a regex that must occur in the
# `readelf --debug-dump=info` output of the object
EXPECT = {
    "t01-base.s": [
        r"DW_TAG_base_type", r"DW_AT_name.*: int", r"DW_AT_name.*: unsigned",
        r"DW_AT_name.*: char", r"DW_AT_name.*: long int", r"DW_AT_name.*: double",
        r"DW_TAG_variable", r"DW_AT_name.*: g", r"DW_AT_external",
        r"DW_AT_name.*: s", r"DW_AT_name.*: t", r"DW_AT_name.*: loc",
        r"DW_OP_addr", r"DW_OP_form_tls_address|DW_OP_GNU_push_tls_address",
        r"DW_OP_fbreg|DW_OP_breg", r"DW_TAG_subprogram", r"DW_AT_name.*: main",
    ],
    "t02-ptr-qual.s": [
        r"DW_TAG_pointer_type", r"DW_TAG_const_type", r"DW_TAG_volatile_type",
        r"DW_TAG_restrict_type", r"DW_TAG_atomic_type", r"DW_TAG_typedef",
        r"DW_AT_name.*: myint", r"DW_AT_name.*: p", r"DW_AT_name.*: q",
        r"DW_AT_name.*: r",
    ],
    "t03-struct.s": [
        r"DW_TAG_structure_type", r"DW_AT_name.*: node", r"DW_AT_byte_size",
        r"DW_TAG_member", r"DW_AT_name.*: v", r"DW_AT_name.*: next",
        r"DW_TAG_union_type", r"DW_AT_name.*: bits", r"DW_AT_bit_size",
        r"DW_AT_data_bit_offset", r"DW_AT_data_member_location",
        r"DW_AT_declaration",
        r"DW_AT_name.*: n", r"DW_AT_name.*: u", r"DW_AT_name.*: b",
    ],
    "t07-bitfield.s": [
        r"DW_AT_name.*: cross", r"DW_AT_name.*: zw", r"DW_AT_name.*: sg",
        r"DW_AT_name.*: edge", r"DW_AT_data_bit_offset.*: 32",
        r"DW_AT_data_bit_offset.*: 31",
        r"DW_AT_data_bit_offset.*: 64", r"DW_AT_data_bit_offset.*: 127",
        r"DW_AT_data_bit_offset.*: 60",
    ],
    "t04-array-enum.s": [
        r"DW_TAG_array_type", r"DW_TAG_subrange_type", r"DW_AT_upper_bound",
        r"DW_AT_name.*: a", r"DW_AT_name.*: m",
        r"DW_TAG_enumeration_type", r"DW_AT_name.*: color",
        r"DW_TAG_enumerator", r"DW_AT_name.*: RED", r"DW_AT_name.*: GREEN",
        r"DW_AT_name.*: BLUE", r"DW_AT_const_value",
    ],
    "t05-func.s": [
        r"DW_TAG_subprogram", r"DW_AT_name.*: add", r"DW_AT_name.*: main",
        r"DW_TAG_formal_parameter", r"DW_AT_name.*: a", r"DW_AT_name.*: b",
        r"DW_AT_prototyped", r"DW_AT_type", r"DW_OP_fbreg|DW_OP_breg",
    ],
    "t06-variadic.s": [
        r"DW_TAG_subroutine_type", r"DW_AT_prototyped",
        r"DW_TAG_unspecified_parameters", r"DW_TAG_pointer_type",
        r"DW_AT_name.*: fp", r"DW_AT_name.*: main",
    ],
}


# bit-field structs checked against gcc via gdb `ptype/o`: the expected
# "byte:bit | width" layout is taken from the SAME struct compiled by gcc -g,
# never hand-computed. Skipped (with a note) when gdb or gcc is not installed.
GDB_STRUCTS = {
    "t03-struct.s": ["bits"],
    "t07-bitfield.s": ["cross", "zw", "sg", "edge", "w60"],
}

GDB_REF_C = """/* reference layouts for the gdb ptype/o comparison (gcc -g) */
struct bits { int a:3; unsigned int b:5; int c; };
struct cross { int a:20; int b:20; };
struct zw { int a:5; int :0; int b:5; };
struct sg { int s:4; unsigned int u:28; };
struct edge { int a:31; int b:1; long long c:63; long long d:1; };
struct w60 { unsigned long long x:60; unsigned long long y:4; };
/* gcc emits no debug info for unused types: define one object per struct so
   the reference .o actually carries the DWARF we parse with ptype/o */
struct bits v_bits;
struct cross v_cross;
struct zw v_zw;
struct sg v_sg;
struct edge v_edge;
struct w60 v_w60;
"""


def ptype_members(out):
    """Extract (byte_offset, bit, size, name, width) from gdb ptype/o output."""
    res = []
    for m in re.finditer(
            r"/\*\s*(\d+):\s*(\d+)\s*\|\s*(\d+)\s*\*/\s*(?:const\s+|volatile\s+)*"
            r"[A-Za-z_][\w \t]*\s+(\w+)\s*:\s*(\d+)\s*;", out):
        res.append((int(m.group(1)), int(m.group(2)), int(m.group(3)),
                    m.group(4), int(m.group(5))))
    return res


def gdb_ptype(obj, struct):
    r = run(["gdb", "-batch", "-ex", "ptype/o struct %s" % struct, str(obj)])
    return r.stdout + r.stderr


def check_gdb(tid, obj, structs, ref_obj):
    for st in structs:
        ours = ptype_members(gdb_ptype(obj, st))
        ref = ptype_members(gdb_ptype(ref_obj, st))
        check(tid, ours != [],
              "gdb ptype/o struct %s: no members parsed (gdb missing or no debug info?)" % st)
        check(tid, ref != [],
              "gdb ptype/o struct %s: reference .o has no parsed members "
              "(gcc dropped the type? define an object of it in GDB_REF_C)" % st)
        check(tid, ours == ref,
              "struct %s layout differs from gcc: ours=%s gcc=%s" % (st, ours, ref))


# gdb-independent bit-field check: expected DW_AT_data_bit_offset / DW_AT_bit_size
# per member, read back with readelf. The values follow the gcc x86_64 layout of
# the same struct (little-endian, LSB-first inside the storage unit): a bit-field
# at byte offset O, bit position P inside its unit has data_bit_offset = 8*O + P
# (DWARF 4 semantics = the Core/Debug.lean contract). gdb/gcc cross-checks above
# verify the same layouts when those tools exist.
BITFIELD_EXPECT = {
    "t03-struct.s": {
        # struct bits { int a:3; unsigned b:5; int c; } (size 8):
        # a = unit byte 0, bit 0 -> 0; b shares the unit, bit 3 -> 3; c plain @4
        "bits": [("a", 0, 3), ("b", 3, 5)],
    },
    "t07-bitfield.s": {
        # struct cross { int a:20; int b:20; } (size 8):
        # SysV x86-64: an int bit-field never crosses its own 4-byte storage
        # unit, so gcc puts b at byte 4 bit 0 -> 32 (not a cross-unit layout)
        "cross": [("a", 0, 20), ("b", 32, 20)],
        # struct zw { int a:5; int :0; int b:5; } (size 8):
        # the anonymous :0 ends the unit, b starts at byte 4 bit 0 -> 32
        "zw": [("a", 0, 5), ("b", 32, 5)],
        # struct sg { int s:4; unsigned u:28; } (size 4): s -> 0, u -> 4
        "sg": [("s", 0, 4), ("u", 4, 28)],
        # struct edge { int a:31; int b:1; long long c:63; long long d:1; }:
        # a -> 0; b at bit 31 -> 31; c = unit byte 8, bit 0 -> 64; d = bit 63 -> 127
        "edge": [("a", 0, 31), ("b", 31, 1), ("c", 64, 63), ("d", 127, 1)],
        # struct w60 { unsigned long long x:60; unsigned long long y:4; }:
        # x -> 0, y -> 60 (bits 60..63 of the byte-0 unit)
        "w60": [("x", 0, 60), ("y", 60, 4)],
    },
}


def die_blocks(info_out):
    """Split `readelf --debug-dump=info` output into (level, tag, attrs) DIEs."""
    dies = []
    cur = None
    for line in info_out.splitlines():
        m = re.match(r"\s*<(\d+)><[0-9a-f]+>: Abbrev Number: \d+ \((DW_TAG_\w+)\)", line)
        if m:
            cur = {"level": int(m.group(1)), "tag": m.group(2), "attrs": {}}
            dies.append(cur)
            continue
        m = re.match(r"\s*<[0-9a-f]+>\s+DW_AT_(\w+)\s*:\s*(.*)", line)
        if m and cur is not None:
            cur["attrs"][m.group(1)] = m.group(2).strip()
    return dies


def attr_name(v):
    """DW_AT_name value: '(indirect string, offset: 0x..): bits' -> 'bits'."""
    m = re.search(r":\s*([^:]+)$", v)
    return (m.group(1) if m else v).strip()


def check_struct_bitfields(tid, fname, info_out):
    dies = die_blocks(info_out)
    check(tid, not any("bit_offset" in d["attrs"] for d in dies),
          "DW_AT_bit_offset must not appear (bit-fields use DW_AT_data_bit_offset)")
    for struct, members in BITFIELD_EXPECT.get(fname, {}).items():
        idx = next((i for i, d in enumerate(dies)
                    if d["tag"] == "DW_TAG_structure_type"
                    and attr_name(d["attrs"].get("name", "")) == struct), None)
        check(tid, idx is not None, "struct %s not found in .debug_info" % struct)
        if idx is None:
            continue
        lvl = dies[idx]["level"]
        kids = {}
        for d in dies[idx + 1:]:
            if d["level"] <= lvl:
                break
            if d["level"] == lvl + 1 and d["tag"] == "DW_TAG_member":
                kids[attr_name(d["attrs"].get("name", ""))] = d
        for (name, bitoff, width) in members:
            d = kids.get(name)
            check(tid, d is not None, "struct %s: member %s missing" % (struct, name))
            if d is None:
                continue
            check(tid, d["attrs"].get("data_bit_offset") == str(bitoff),
                  "struct %s.%s: data_bit_offset=%s want %d"
                  % (struct, name, d["attrs"].get("data_bit_offset"), bitoff))
            check(tid, d["attrs"].get("bit_size") == str(width),
                  "struct %s.%s: bit_size=%s want %d"
                  % (struct, name, d["attrs"].get("bit_size"), width))
            check(tid, "data_member_location" not in d["attrs"],
                  "struct %s.%s: bit-field must not carry DW_AT_data_member_location"
                  % (struct, name))


def main():
    if not CC.exists():
        print("c23cc not built at %s" % CC)
        return 1
    OUT.mkdir(parents=True, exist_ok=True)
    files = sorted(TESTS.glob("*.s"))
    if not files:
        print("no test files in %s" % TESTS)
        return 1
    for f in files:
        tid = f.name
        obj = OUT / (f.stem + ".o")
        r = run([str(CC), "-c", str(f), "-o", str(obj)])
        if f.name.startswith("err-"):
            check(tid, r.returncode != 0,
                  "malformed record must fail to assemble (rc=%d)" % r.returncode)
            continue
        check(tid, r.returncode == 0,
              "assembly failed: %s" % (r.stderr.strip()[-300:] or r.stdout.strip()[-300:]))
        if r.returncode != 0:
            continue
        secs = run(["readelf", "-S", str(obj)]).stdout
        for s in (".debug_info", ".debug_abbrev", ".debug_str"):
            check(tid, s in secs, "missing section %s" % s)
        info = run(["readelf", "--debug-dump=info", str(obj)])
        out = info.stdout + info.stderr
        check(tid, info.returncode == 0, "readelf --debug-dump=info failed")
        check(tid, not re.search(r"does not exist|not zero terminated|Unable to", info.stderr),
              "readelf complained: %s" % info.stderr.strip()[:200])
        for pat in EXPECT.get(f.name, []):
            check(tid, re.search(pat, out) is not None,
                  "expected pattern %r not in .debug_info dump" % pat)
        if f.name in BITFIELD_EXPECT:
            check_struct_bitfields(tid, f.name, out)
        if f.name in GDB_STRUCTS and shutil.which("gdb") and shutil.which("gcc"):
            ref_c = OUT / "gdb-ref.c"
            ref_c.write_text(GDB_REF_C)
            ref_obj = OUT / "gdb-ref.o"
            rc = run(["gcc", "-g", "-c", str(ref_c), "-o", str(ref_obj)])
            if rc.returncode == 0:
                check_gdb(tid, obj, GDB_STRUCTS[f.name], ref_obj)
            else:
                check(tid, False, "gcc -g failed on the reference structs")
        elif f.name.endswith(".s") and f.name in GDB_STRUCTS:
            print("note: gdb/gcc not installed, skipping the ptype/o comparison for %s" % f.name)
    if failures:
        for x in failures:
            print("FAIL %s: %s" % (x["test"], x["problem"]))
        print("%d failure(s) over %d files" % (len(failures), len(files)))
        return 1
    print("dbg-asm: %d files, all checks passed" % len(files))
    return 0


if __name__ == "__main__":
    sys.exit(main())
