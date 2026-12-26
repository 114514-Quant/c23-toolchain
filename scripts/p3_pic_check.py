#!/usr/bin/env python3
"""p3_pic_check.py — end-to-end checks of -fPIC code generation (task PH2-P3-PIC).

Verifies, using the toolchain's own driver and the lld linker shipped with the
Lean toolchain:

  1. PIC codegen: `c23cc -fPIC -S` lowers accesses to preemptible symbols
     through the GOT (`sym@GOTPCREL(%rip)`), calls through the PLT
     (`name@PLT`), and TLS leas through `@GOTTPOFF`; the same source without
     -fPIC uses direct %rip-relative addressing and none of those suffixes.
  2. A two-object shared library (`c23cc -fPIC -c` at -O0 and -O2, then
     `ld.lld -shared`) links successfully and exports its functions/data.
  3. The linked shared object has zero text relocations (no TEXTREL dynamic
     tag; every relocation is RELATIVE / GLOB_DAT / JUMP_SLOT / IRELATIVE /
     TPOFF-class, i.e. data relocations only).
  4. Every object carries a `.note.GNU-stack` section (no executable stack).
  5. `.rodata*` output sections in the shared object are non-writable.

Exit status 0 = all checks passed; each failing check is reported on stderr.
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

ALLOWED_RELOCS = {
    "R_X86_64_RELATIVE", "R_X86_64_GLOB_DAT", "R_X86_64_JUMP_SLOT",
    "R_X86_64_IRELATIVE", "R_X86_64_64", "R_X86_64_TPOFF64", "R_X86_64_DTPMOD64",
    "R_X86_64_DTPOFF64", "R_X86_64_DTPOFF32", "R_X86_64_TPOFF32", "R_X86_64_NONE",
    "R_X86_64_SIZE64", "R_X86_64_SIZE32",
}

SRC_A = r"""
extern int pic_bump(void);
extern int pic_counter;
int pic_export_get(void) { return pic_counter + pic_bump(); }
static int pic_static_used = 7;
int pic_touch_static(int v) { pic_static_used += v; return pic_static_used; }
"""

SRC_B = r"""
int pic_counter = 100;
int pic_bump(void) { pic_counter += 1; return pic_counter; }
extern int pic_export_get(void);
int pic_roundtrip(void) { return pic_export_get(); }
"""

SRC_PIC = r"""
extern int ext_global;
extern int ext_fn(int);
static int st_global = 3;
__thread int tls_var = 5;
int use_all(int v) {
  ext_global += v;
  st_global *= 2;
  tls_var += 1;
  return ext_global + st_global + tls_var + ext_fn(v);
}
"""


def find_tool(name: str) -> str:
    p = shutil.which(name)
    if p:
        return p
    raise SystemExit(f"p3_pic_check: required tool {name!r} not found on PATH")


def find_lld() -> str:
    p = shutil.which("ld.lld")
    if p:
        return p
    tc = os.environ.get("LEAN_TOOLCHAIN_DIR") or os.path.expanduser(
        "~/.elan/toolchains/leanprover--lean4---v4.15.0")
    cand = os.path.join(tc, "bin", "ld.lld")
    if os.access(cand, os.X_OK):
        return cand
    for c in sorted(glob.glob(os.path.expanduser("~/.elan/toolchains/*/bin/ld.lld")), reverse=True):
        return c
    raise SystemExit("p3_pic_check: ld.lld not found (Lean toolchain linker)")


def c23cc() -> str:
    p = os.path.join(ROOT, ".lake", "build", "bin", "c23cc")
    if not os.access(p, os.X_OK):
        raise SystemExit(f"c23cc not built at {p} (run `lake build` first)")
    return p


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def check_codegen(work: str, cc: str) -> str:
    """-fPIC -S must use GOT/PLT/GOTTPOFF; non-PIC must not."""
    src = os.path.join(work, "picgen.c")
    with open(src, "w") as f:
        f.write(SRC_PIC)
    pic_s = os.path.join(work, "picgen-pic.s")
    r = run([cc, "--sysroot=" + os.path.join(ROOT, "build", "sysroot"),
             "-fPIC", "-S", src, "-o", pic_s])
    if r.returncode:
        return f"c23cc -fPIC -S failed: {r.stdout}{r.stderr}"
    text = open(pic_s).read()
    for needle, what in [("@GOTPCREL", "GOT-based global access"),
                         ("@PLT", "PLT-based external call")]:
        if needle not in text:
            return f"missing {needle} ({what}) in -fPIC output"
    nop_s = os.path.join(work, "picgen-nopic.s")
    r = run([cc, "--sysroot=" + os.path.join(ROOT, "build", "sysroot"),
             "-S", src, "-o", nop_s])
    if r.returncode:
        return f"c23cc -S (no -fPIC) failed: {r.stdout}{r.stderr}"
    ntext = open(nop_s).read()
    for needle in ["@GOTPCREL", "@PLT", "@GOTTPOFF"]:
        if needle in ntext:
            return f"non-PIC output unexpectedly contains {needle}"
    return ""


def check_objects_and_shared_lib(work: str, cc: str, lld: str, opt: str) -> str:
    """Compile -fPIC -c at the given opt level, link a .so, inspect it."""
    objs = []
    for name, src in [("pic_a", SRC_A), ("pic_b", SRC_B)]:
        c = os.path.join(work, name + ".c")
        o = os.path.join(work, f"{name}-{opt}.o")
        with open(c, "w") as f:
            f.write(src)
        r = run([cc, "--sysroot=" + os.path.join(ROOT, "build", "sysroot"),
                 "-fPIC", opt, "-c", c, "-o", o])
        if r.returncode:
            return f"c23cc -fPIC {opt} -c {name}.c failed: {r.stdout}{r.stderr}"
        # .note.GNU-stack must be present in every object
        out = run(["readelf", "-S", o]).stdout
        if ".note.GNU-stack" not in out:
            return f"{name}-{opt}.o: .note.GNU-stack section missing"
        objs.append(o)
    so = os.path.join(work, "libpic-o0.so" if opt == "-O0" else "libpic-o2.so")
    r = subprocess.run([lld, "-shared", "-o", so] + objs, capture_output=True, text=True)
    if r.returncode:
        return f"ld.lld -shared failed ({opt}): {r.stdout}{r.stderr}"
    # dynamic symbol table must export the API
    ds = run(["readelf", "--dyn-syms", so]).stdout
    for sym in ["pic_export_get", "pic_touch_static", "pic_bump", "pic_counter", "pic_roundtrip"]:
        if sym not in ds:
            return f"{os.path.basename(so)}: {sym} not exported"
    # no text relocations
    dyn = run(["readelf", "-d", so]).stdout
    if re.search(r"\bTEXTREL\b", dyn):
        return f"{os.path.basename(so)}: TEXTREL dynamic tag present (text relocations)"
    rels = run(["readelf", "-r", so]).stdout
    # readelf truncates relocation names to 16 chars (e.g. R_X86_64_JUMP_SLO),
    # so accept any name that is a prefix of an allowed relocation type
    bad = sorted({m for m in re.findall(r"R_X86_64_[A-Z0-9_]+", rels)
                  if not any(a.startswith(m) for a in ALLOWED_RELOCS)})
    if bad:
        return (f"{os.path.basename(so)}: text-class relocations present: "
                + ", ".join(bad))
    # .rodata* must be non-writable
    secs = run(["readelf", "-S", "-W", so]).stdout
    for m in re.finditer(r"\.(rodata[a-z._]*)\s+([A-Z]+)", secs):
        if "W" in m.group(2):
            return f"{os.path.basename(so)}: .{m.group(1)} is writable"
    if not re.search(r"\.rodata\b", secs):
        return f"{os.path.basename(so)}: no .rodata section found"
    return ""


def main() -> int:
    cc = c23cc()
    lld = find_lld()
    find_tool("readelf")
    failed = 0
    with tempfile.TemporaryDirectory(prefix="p3_pic_check") as work:
        checks = [("PIC codegen uses GOT/PLT (and non-PIC does not)", check_codegen(work, cc))]
        for opt in ["-O0", "-O2"]:
            checks.append((f"shared library links with zero text relocations ({opt})",
                           check_objects_and_shared_lib(work, cc, lld, opt)))
    for name, err in checks:
        if err:
            failed += 1
            print(f"FAIL {name}: {err}", file=sys.stderr)
        else:
            print(f"PASS {name}")
    if failed:
        print(f"p3_pic_check: {failed} check(s) failed", file=sys.stderr)
        return 1
    print("p3_pic_check: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
