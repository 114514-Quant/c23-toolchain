#!/usr/bin/env python3
"""p3_shared_check.py — end-to-end checks of `c23cc -shared` (task PH2-P3-SHARED).

Verifies, using the toolchain's own driver, the lld linker shipped with the Lean
toolchain and the host glibc runtime loader:

  1. Structure of the produced shared object (at -O0 and -O2): ELF type ET_DYN;
     PT_LOAD / PT_DYNAMIC / PT_TLS / PT_GNU_STACK program headers (GNU_STACK
     non-executable, no RWX segment); the dynamic tags ld.so needs (DT_HASH,
     DT_STRTAB, DT_SYMTAB, DT_RELA*, DT_SONAME when requested, BIND_NOW) and no
     DT_TEXTREL; the expected sections (.dynsym/.dynstr/.hash/.rela.dyn/
     .rela.plt/.plt/.text/.data/.tdata/.dynamic/.symtab); the exported API in
     .dynsym; only data-class relocations (no text relocations).
  2. Runtime behaviour under the host glibc ld.so (ctypes dlopen): exported
     functions compute, exported data is readable and mutable, static state is
     private per load, constructors ran at load time, initial-exec TLS works —
     and every observable value matches a reference shared object built from the
     same sources by the host clang (`clang -shared -nostdlib -fPIC`).
  3. A freestanding executable linked against the shared object (clang -c for
     the main object, `ld.lld -dynamic-linker` for the link) runs and its exit
     status proves both directions of the dynamic link: it calls into the
     library and the library calls back into the executable (PLT/JUMP_SLOT).

Exit status 0 = all checks passed; each failing check is reported on stderr.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

LIB_A = r"""extern int shared_counter;
int shared_get(void) { return shared_counter; }
static int shared_static = 41;
int shared_bump_static(void) { shared_static += 1; return shared_static; }
__thread int shared_tls = 10;
int shared_tls_get(void) { return shared_tls; }
int shared_tls_set(int v) { shared_tls = v; return shared_tls; }
"""

LIB_B = r"""int shared_counter = 100;
int shared_data_export = 7;
int shared_compute(int a, int b) { return a * 2 + b; }
const char *shared_str(void) { return "shared ok"; }
"""

# the constructor must run at load time; a separate object so the dlopen check
# can observe it without calling into the host
LIB_CTOR = r"""static int ctor_ran = 0;
__attribute__((constructor)) static void shared_ctor(void) { ctor_ran = 1; }
int shared_ctor_ran(void) { return ctor_ran; }
"""

# the host-link build adds an import: shared_host_value is defined in the main
# executable and exported with --export-dynamic; the library reaches it through
# the PLT (R_X86_64_JUMP_SLOT)
LIB_HOST = r"""extern int shared_host_value(void);
int shared_call_host(void) { return shared_host_value(); }
"""

# shared_host_value is defined in the main executable; the exit status proves
# both directions of the dynamic link.
MAIN_C = r"""extern int shared_compute(int, int);
extern int shared_data_export;
extern int shared_call_host(void);
int shared_host_value(void) { return 3; }
static void shared_exit(int code) {
  __asm__ volatile ("movl $60, %%eax; movl %0, %%edi; syscall"
                    :: "r"(code) : "rax", "edi");
  __builtin_unreachable();
}
void _start(void) {
  shared_exit(shared_compute(20, 1) + shared_data_export + shared_call_host());
}
"""


def find_tool(name: str) -> str:
    p = shutil.which(name)
    if p:
        return p
    raise SystemExit(f"p3_shared_check: required tool {name!r} not found on PATH")


def find_lld() -> str:
    p = shutil.which("ld.lld")
    if p:
        return p
    tc = os.environ.get("LEAN_TOOLCHAIN_DIR") or os.path.expanduser(
        "~/.elan/toolchains/leanprover--lean4---v4.15.0")
    cand = os.path.join(tc, "bin", "ld.lld")
    if os.access(cand, os.X_OK):
        return cand
    raise SystemExit("p3_shared_check: ld.lld not found (Lean toolchain linker)")


def c23cc() -> str:
    p = os.path.join(ROOT, ".lake", "build", "bin", "c23cc")
    if not os.access(p, os.X_OK):
        raise SystemExit(f"c23cc not built at {p} (run `lake build` first)")
    return p


def sysroot() -> str:
    p = os.path.join(ROOT, "build", "sysroot")
    return p if os.path.isdir(p) else "/"


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def readelf(*args):
    r = run(["readelf", *args])
    if r.returncode:
        raise AssertionError(f"readelf {' '.join(args)} failed: {r.stderr}")
    return r.stdout


def build_lib(work: str, cc: str, opt: str, tag: str, out: str, soname: str,
              extra=()) -> str:
    """Compile the library objects with c23cc and link them with -shared."""
    objs = []
    for name, src in [("lib_a", LIB_A), ("lib_b", LIB_B),
                      ("lib_ctor", LIB_CTOR)] + list(extra):
        c = os.path.join(work, name + ".c")
        with open(c, "w") as f:
            f.write(src)
        o = os.path.join(work, f"{name}-{tag}.o")
        r = run([cc, "--sysroot=" + sysroot(), "-fPIC", opt, "-c", c, "-o", o])
        if r.returncode:
            return f"c23cc -fPIC {opt} -c {name}.c failed: {r.stdout}{r.stderr}"
        objs.append(o)
    r = run([cc, "-shared", "-Wl,-soname," + soname, "-o", out] + objs)
    if r.returncode:
        return f"c23cc -shared failed ({opt}): {r.stdout}{r.stderr}"
    return ""


def check_structure(work: str, cc: str, opt: str, tag: str) -> str:
    """The shared object must have the ELF structure glibc's ld.so relies on."""
    so = os.path.join(work, f"libshared-{tag}.so")
    err = build_lib(work, cc, opt, tag, so, f"libshared-{tag}.so.1",
                    extra=[("lib_host", LIB_HOST)])
    if err:
        return err
    try:
        h = readelf("-h", so)
        if not re.search(r"Type:\s+DYN", h):
            return "ELF type is not ET_DYN"
        ph = readelf("-lW", so)
        types = re.findall(r"^\s+(LOAD|DYNAMIC|TLS|GNU_STACK|GNU_RELRO)", ph, re.M)
        for need in ["LOAD", "DYNAMIC", "GNU_STACK"]:
            if need not in types:
                return f"missing PT_{need} program header"
        if "TLS" not in types:
            return "missing PT_TLS program header (the library uses __thread)"
        # every LOAD must be page-aligned in address and no segment may be RWX
        for m in re.finditer(r"^\s+LOAD\s+0x(\w+)\s+0x(\w+).*?\s([RWE ]{3})\s", ph, re.M):
            if int(m.group(2), 16) % 0x1000:
                return f"PT_LOAD at vaddr {m.group(2)} is not page-aligned"
            if "W" in m.group(3) and "E" in m.group(3):
                return "executable writable segment (RWX)"
        gs = re.search(r"^\s+GNU_STACK\s.*?\s([RWE ]{3})\s", ph, re.M)
        if gs and "E" in gs.group(1):
            return "GNU_STACK is executable"
        # dynamic tags
        dyn = readelf("-dW", so)
        for dt in ["HASH", "STRTAB", "SYMTAB", "RELA", "STRSZ", "SYMENT"]:
            if f"({dt})" not in dyn:
                return f"missing DT_{dt} dynamic entry"
        if "SONAME" not in dyn or f"libshared-{tag}.so.1" not in dyn:
            return "DT_SONAME missing or wrong"
        if "TEXTREL" in dyn:
            return "DT_TEXTREL present (text relocations)"
        if "BIND_NOW" not in dyn:
            return "DT_FLAGS BIND_NOW missing"
        # sections
        secs = readelf("-SW", so)
        for sec in [".dynsym", ".dynstr", ".hash", ".rela.dyn", ".rela.plt",
                    ".plt", ".text", ".data", ".tdata", ".dynamic", ".symtab"]:
            if not re.search(re.escape(sec) + r"\b", secs):
                return f"missing {sec} section"
        # exported API
        ds = readelf("--dyn-syms", so)
        for sym in ["shared_compute", "shared_get", "shared_bump_static",
                    "shared_tls_get", "shared_tls_set", "shared_counter",
                    "shared_data_export", "shared_call_host", "shared_str"]:
            if not re.search(r"\b" + sym + r"\b", ds):
                return f"{sym} not exported in .dynsym"
        if " UND " in ds and not re.search(r"shared_host_value", ds):
            pass  # imports are allowed; the host callback is resolved at exec link time
        # relocations: data-class only
        rels = readelf("-rW", so)
        allowed = {"R_X86_64_RELATIVE", "R_X86_64_GLOB_DAT", "R_X86_64_JUMP_SLOT",
                   "R_X86_64_64", "R_X86_64_TPOFF64", "R_X86_64_DTPMOD64",
                   "R_X86_64_DTPOFF64", "R_X86_64_IRELATIVE", "R_X86_64_NONE"}
        bad = sorted({m for m in re.findall(r"R_X86_64_[A-Z0-9_]+", rels) if m not in allowed})
        if bad:
            return "text-class relocations present: " + ", ".join(bad)
        return ""
    except AssertionError as e:
        return str(e)


def check_runtime(work: str, cc: str, clang: str, opt: str, tag: str) -> str:
    """Load the library with the host ld.so and compare against a clang-built
    reference built from the same sources.  The dlopened library must be
    self-contained: our objects are BIND_NOW, so an unresolved import would
    abort the load (the host-callback import is exercised by check_host_link)."""
    ours = os.path.join(work, f"libshared-{tag}.so")
    err = build_lib(work, cc, opt, tag, ours, f"libshared-{tag}.so.1")
    if err:
        return err
    ref = os.path.join(work, f"libref-{tag}.so")
    srcs = [os.path.join(work, n + ".c")
            for n in ("lib_a", "lib_b", "lib_ctor")]
    r = run([clang, "-shared", "-nostdlib", "-fPIC", opt] + srcs + ["-o", ref])
    if r.returncode:
        return f"clang reference build failed: {r.stdout}{r.stderr}"
    import ctypes
    try:
        u = ctypes.CDLL(ours)
        v = ctypes.CDLL(ref)
    except OSError as e:
        return f"dlopen failed: {e}"
    for lib in (u, v):
        lib.shared_compute.restype = ctypes.c_int
        lib.shared_compute.argtypes = [ctypes.c_int, ctypes.c_int]
        lib.shared_get.restype = ctypes.c_int
        lib.shared_bump_static.restype = ctypes.c_int
        lib.shared_tls_get.restype = ctypes.c_int
        lib.shared_tls_set.restype = ctypes.c_int
        lib.shared_tls_set.argtypes = [ctypes.c_int]
        lib.shared_ctor_ran.restype = ctypes.c_int
        lib.shared_str.restype = ctypes.c_char_p
    checks = [
        ("shared_compute(2,3)", u.shared_compute(2, 3), v.shared_compute(2, 3), 7),
        ("shared_compute(-4,100)", u.shared_compute(-4, 100), v.shared_compute(-4, 100), 92),
        ("shared_get (imported data)", u.shared_get(), u.shared_get(), 100),
        ("ref shared_get", v.shared_get(), v.shared_get(), 100),
        ("shared_counter data export",
         ctypes.c_int.in_dll(u, "shared_counter").value,
         ctypes.c_int.in_dll(v, "shared_counter").value, 100),
        ("shared_data_export",
         ctypes.c_int.in_dll(u, "shared_data_export").value,
         ctypes.c_int.in_dll(v, "shared_data_export").value, 7),
        ("ctor ran", u.shared_ctor_ran(), v.shared_ctor_ran(), 1),
        ("static state bump", u.shared_bump_static(), v.shared_bump_static(), 42),
        ("static state bump 2", u.shared_bump_static(), v.shared_bump_static(), 43),
        ("tls initial", u.shared_tls_get(), v.shared_tls_get(), 10),
        ("tls set", u.shared_tls_set(5), v.shared_tls_set(5), 5),
        ("tls after set", u.shared_tls_get(), v.shared_tls_get(), 5),
        ("rodata string", u.shared_str(), v.shared_str(), b"shared ok"),
    ]
    for name, got_u, got_v, want in checks:
        if got_u != want or got_v != want:
            return (f"{name}: ours={got_u!r} ref={got_v!r} expected {want!r}"
                    f" (opt {opt})")
    return ""


def check_host_link(work: str, cc: str, clang: str, lld: str, opt: str,
                    tag: str) -> str:
    """A freestanding executable linked against our shared object must run, and
    the library must be able to call back into the executable."""
    # the file name must match the DT_SONAME: ld.so resolves the DT_NEEDED
    # entry (the soname) through $ORIGIN
    so = os.path.join(work, f"libshared-{tag}.so.1")
    err = build_lib(work, cc, opt, tag, so, os.path.basename(so),
                    extra=[("lib_host", LIB_HOST)])
    if err:
        return err
    m = os.path.join(work, "main.c")
    with open(m, "w") as f:
        f.write(MAIN_C)
    mo = os.path.join(work, f"main-{tag}.o")
    r = run([clang, "-fPIC", opt, "-c", m, "-o", mo])
    if r.returncode:
        return f"clang -c main failed: {r.stdout}{r.stderr}"
    exe = os.path.join(work, f"main-{tag}")
    r = run([lld, "-dynamic-linker", "/usr/lib64/ld-linux-x86-64.so.2",
             "--export-dynamic", "-e", "_start", "-rpath", "$ORIGIN",
             mo, so, "-o", exe])
    if r.returncode:
        return f"ld.lld dynamic link failed: {r.stdout}{r.stderr}"
    p = subprocess.run([exe], capture_output=True, timeout=30)
    # 41 (compute) + 7 (data) + 3 (callback) = 51
    if p.returncode != 51:
        return (f"dynamic executable exited {p.returncode}, expected 51 "
                f"(stderr: {p.stderr.decode(errors='replace')[:200]})")
    return ""


def main() -> int:
    cc = c23cc()
    clang = find_tool("clang")
    lld = find_lld()
    find_tool("readelf")
    failed = 0
    with tempfile.TemporaryDirectory(prefix="p3_shared_check") as work:
        checks = []
        for tag, opt in [("o0", "-O0"), ("o2", "-O2")]:
            checks.append((f"shared object structure ({opt})", check_structure(work, cc, opt, tag)))
            checks.append((f"runtime under glibc ld.so matches clang reference ({opt})",
                           check_runtime(work, cc, clang, opt, tag)))
            checks.append((f"freestanding executable links and runs against the library ({opt})",
                           check_host_link(work, cc, clang, lld, opt, tag)))
        for name, err in checks:
            if err:
                failed += 1
                print(f"FAIL {name}: {err}", file=sys.stderr)
            else:
                print(f"PASS {name}")
    if failed:
        print(f"p3_shared_check: {failed} check(s) failed", file=sys.stderr)
        return 1
    print("p3_shared_check: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
