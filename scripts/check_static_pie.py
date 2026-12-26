#!/usr/bin/env python3
"""check_static_pie.py — acceptance check for c23cc executables: default static non-PIE
and explicit static PIE (ELEC-500, Nemo decision 2026-12-22). LOCKED (Leader-owned).

    python3 scripts/check_static_pie.py --cc <path/to/c23cc> [--sysroot DIR] [--keep] [--json FILE]

Uses only the Python standard library, the system binutils (`readelf`, `nm`) and the
compiler passed with --cc. The script works from a fresh temporary directory, so it can be
run from outside the source tree against a packaged compiler. Without --sysroot the
compiler's own default sysroot is used. With --sysroot DIR, `--sysroot=DIR` is passed to
every compile and link.

Checks (each one prints PASS or FAIL; the exit status is 1 if any check fails, 2 on a usage
error):
  default    `c23cc main.c aux.c` (no options) gives ELF type ET_EXEC with no PT_INTERP, no
             DT_NEEDED and no TEXTREL, runs, and prints the expected output. The program
             tests global pointer initializers, constructor/destructor/atexit order, argv
             and environment, TLS in the main thread and in a second thread (including a
             TLS initializer that holds an address), errno, and libc calls (stdio to a file,
             malloc, qsort, snprintf, strtod, setjmp/longjmp).
  pie        `c23cc -fPIE -pie main.c aux.c` gives ET_DYN with no PT_INTERP, no DT_NEEDED,
             no TEXTREL and no writable+executable segment. It runs directly with the same
             output, and the load base computed from the runtime address of a global
             minus its `nm` value is not 0, so the image really was relocated.
  pie-O2     the same at -O2.
  pie-split  `-fPIE -c` for each file, then link with `-pie main.o aux.o`.
  fpie-nolink  `-fPIE` without `-pie` still links a static ET_EXEC (as in GCC, -fPIE alone
             only changes code generation).
  shared     `c23cc -shared -fPIC lib.c` still gives an ET_DYN shared object with
             PT_DYNAMIC, no PT_INTERP and no TEXTREL, with the API in .dynsym. It loads
             with ctypes (host ld.so) and computes the expected values.
Every compile and link must finish with exit status 0 and print no "warning" or "error"
on stderr.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile

AUX_C = r"""
int aux_val = 5;
static int aux_hidden = 11;
int *aux_ptr = &aux_hidden;            /* relocated pointer defined in another object */
int aux_twice(int x) { return 2 * x + *aux_ptr - 11; }
"""

MAIN_C = r"""
#include <errno.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>

extern int aux_val;
extern int *aux_ptr;
int aux_twice(int x);

int g_val = 42;                            /* global: its nm value gives the load base */
int *g_ptr = &g_val;                       /* R_X86_64_64 to .data */
int *g_aux = &aux_val;                     /* cross-object data pointer */
const char *g_str = "static-string";       /* pointer into .rodata */
static int add1(int x) { return x + 1; }
int (*g_fn)(int) = add1;                   /* function pointer */
int (*g_auxfn)(int) = aux_twice;           /* cross-object function pointer */
struct ent { const char *name; int *p; int (*f)(int); };
struct ent g_tab[] = { { "a", &g_val, add1 }, { "b", 0, 0 } };
const char *const g_names[] = { "x", "yy", "zzz" };
static char g_buf[16] = "0123456789";
char *g_bufp = g_buf + 3;                  /* pointer with addend */

_Thread_local int t_val = 7;
_Thread_local int *t_ptr = &g_val;         /* TLS initializer holding an address */

static char order[8];
static int norder;
__attribute__((constructor)) static void ctor_a(void) { order[norder++] = 'a'; }
__attribute__((constructor)) static void ctor_b(void) { order[norder++] = 'b'; }
__attribute__((destructor)) static void dtor_z(void) { printf("dtor\n"); fflush(stdout); }
static void at_exit_fn(void) { printf("atexit\n"); }

static int thr(void *arg)
{
	t_val += 2;
	*(int *)arg = t_val + (t_ptr == &g_val ? 100 : 0);
	return 0;
}

static int cmp_int(const void *a, const void *b)
{
	int x = *(const int *)a, y = *(const int *)b;
	return (x > y) - (x < y);
}

static jmp_buf jb;
static void jump(int v) { longjmp(jb, v); }

int main(int argc, char **argv)
{
	order[norder] = 0;
	printf("ctors=%s\n", order);
	printf("args=%d %s %s\n", argc, argc > 1 ? argv[1] : "-", argc > 2 ? argv[2] : "-");
	const char *e = getenv("CHECK_STATIC_PIE_ENV");
	printf("env=%s\n", e ? e : "(null)");
	printf("ptr=%d %d %d\n", g_ptr == &g_val, *g_ptr, *g_aux);
	printf("str=%s fn=%d auxfn=%d\n", g_str, g_fn(1), g_auxfn(20));
	printf("tab=%s %d %d %s\n", g_tab[0].name, *g_tab[0].p, g_tab[0].f(9), g_tab[1].name);
	printf("names=%s %s %s bufp=%s\n", g_names[0], g_names[1], g_names[2], g_bufp);
	printf("aux=%d\n", *aux_ptr);

	int r = 0;
	thrd_t th;
	if (thrd_create(&th, thr, &r) != thrd_success) { printf("thrd_create failed\n"); return 3; }
	thrd_join(th, 0);
	printf("tls main=%d tptr=%d thread=%d\n", t_val, t_ptr == &g_val, r);

	errno = 0;
	long big = strtol("99999999999999999999", 0, 10);
	printf("errno=%d big=%d\n", errno == ERANGE, big == 9223372036854775807L);

	int v[6] = { 5, 3, 9, 1, 7, 2 };
	qsort(v, 6, sizeof v[0], cmp_int);
	printf("qsort=%d%d%d%d%d%d\n", v[0], v[1], v[2], v[3], v[4], v[5]);

	char *m = malloc(64);
	if (!m) return 4;
	snprintf(m, 64, "%s|%d|%.3f|%x", "fmt", -12, strtod("2.5e1", 0), 255u);
	printf("snprintf=%s\n", m);
	free(m);

	FILE *f = fopen("check_static_pie.txt", "w");
	if (!f) return 5;
	fputs("file-line\n", f);
	fclose(f);
	char line[32] = { 0 };
	f = fopen("check_static_pie.txt", "r");
	if (!f || !fgets(line, sizeof line, f)) return 6;
	fclose(f);
	printf("file=%s", line);

	int j = setjmp(jb);
	if (j == 0) jump(17);
	printf("longjmp=%d\n", j);

	printf("addr=%#lx\n", (unsigned long)&g_val);
	atexit(at_exit_fn);
	printf("main-end\n");
	return 0;
}
"""

EXPECT_LINES = [
    "ctors=ab",
    "args=3 alpha beta",
    "env=pie-env",
    "ptr=1 42 5",
    "str=static-string fn=2 auxfn=40",
    "tab=a 42 10 b",
    "names=x yy zzz bufp=3456789",
    "aux=11",
    "tls main=7 tptr=1 thread=109",
    "errno=1 big=1",
    "qsort=123579",
    "snprintf=fmt|-12|25.000|ff",
    "file=file-line",
    "longjmp=17",
    None,            # addr=... (checked separately)
    "main-end",
    "atexit",
    "dtor",
]

LIB_C = r"""
int lib_counter = 40;
static int lib_static = 1;
int *lib_ptr = &lib_counter;
int lib_add(int a, int b) { return a + b; }
int lib_get(void) { return *lib_ptr + lib_static; }
"""


class Checker:
    def __init__(self, cc: str, sysroot: str | None, work: str):
        self.cc = cc
        self.sysroot = sysroot
        self.work = work
        self.results: list[dict] = []

    # ------------------------------------------------------------------ helpers
    def run(self, cmd: list[str], **kw) -> subprocess.CompletedProcess:
        return subprocess.run(cmd, cwd=self.work, capture_output=True, text=True,
                              timeout=kw.pop("timeout", 300), **kw)

    def compile(self, args: list[str]) -> list[str]:
        cmd = [self.cc] + ([f"--sysroot={self.sysroot}"] if self.sysroot else []) + args
        p = self.run(cmd)
        errs = []
        if p.returncode != 0:
            errs.append(f"`{' '.join(cmd)}` exited {p.returncode}: {p.stderr.strip()[:600]}")
        elif re.search(r"warning|error", p.stderr, re.I):
            errs.append(f"`{' '.join(cmd)}` printed diagnostics: {p.stderr.strip()[:600]}")
        return errs

    def readelf(self, opt: str, path: str) -> str:
        p = self.run(["readelf", opt, path])
        if p.returncode != 0:
            raise RuntimeError(f"readelf {opt} {path}: {p.stderr.strip()}")
        return p.stdout

    def elf_facts(self, path: str) -> dict:
        hdr = self.readelf("-hW", path)
        m = re.search(r"^\s*Type:\s*(\S+)", hdr, re.M)
        etype = m.group(1) if m else "?"
        ph = self.readelf("-lW", path)
        segs = re.findall(r"^\s+([A-Z_]+|LOOS\+\w+)\s+0x[0-9a-f]+\s+0x([0-9a-f]+)\s+0x[0-9a-f]+\s+"
                          r"0x[0-9a-f]+\s+0x[0-9a-f]+\s+([RWE ]+?)\s+0x", ph, re.M)
        dyn = self.readelf("-dW", path)
        return {
            "type": etype,
            "segments": [s[0] for s in segs],
            "load_vaddrs": [int(s[1], 16) for s in segs if s[0] == "LOAD"],
            "rwx": any(s[0] == "LOAD" and set("RWE") <= set(s[2].replace(" ", "")) for s in segs),
            "interp": bool(re.search(r"^\s+INTERP\b", ph, re.M)) or "program interpreter" in ph,
            "needed": re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", dyn),
            "textrel": "(TEXTREL)" in dyn or bool(re.search(r"\(FLAGS\).*TEXTREL", dyn)),
            "dynamic": bool(re.search(r"^\s+DYNAMIC\b", ph, re.M)),
        }

    def nm_value(self, path: str, sym: str) -> int | None:
        p = self.run(["nm", path])
        for line in p.stdout.splitlines():
            parts = line.split()
            if len(parts) == 3 and parts[2] == sym:
                return int(parts[0], 16)
        return None

    def record(self, name: str, errs: list[str], detail: dict | None = None) -> None:
        ok = not errs
        self.results.append({"check": name, "ok": ok, "errors": errs, **({"detail": detail} if detail else {})})
        print(f"[{'PASS' if ok else 'FAIL'}] {name}" + ("" if ok else ": " + "; ".join(errs)), flush=True)

    # ------------------------------------------------------------------ checks
    def check_exe(self, name: str, compile_steps: list[list[str]], exe: str, want_pie: bool) -> None:
        errs: list[str] = []
        for step in compile_steps:
            errs += self.compile(step)
            if errs:
                return self.record(name, errs)
        path = os.path.join(self.work, exe)
        try:
            f = self.elf_facts(path)
        except RuntimeError as ex:
            return self.record(name, [str(ex)])
        want_type = "DYN" if want_pie else "EXEC"
        if f["type"] != want_type:
            errs.append(f"ELF type {f['type']}, expected {want_type}")
        if f["interp"]:
            errs.append("has PT_INTERP (must run without a dynamic loader)")
        if f["needed"]:
            errs.append(f"has DT_NEEDED {f['needed']} (no external shared libraries allowed)")
        if f["textrel"]:
            errs.append("has TEXTREL")
        if f["rwx"]:
            errs.append("has a writable+executable PT_LOAD segment")
        if want_pie and f["load_vaddrs"] and min(f["load_vaddrs"]) >= 0x10000:
            errs.append(f"lowest PT_LOAD p_vaddr {min(f['load_vaddrs']):#x}: a PIE image is expected to be linked at base 0")
        env = dict(os.environ, CHECK_STATIC_PIE_ENV="pie-env")
        for attempt in range(2):
            try:
                p = subprocess.run([path, "alpha", "beta"], cwd=self.work, capture_output=True,
                                   text=True, timeout=60, env=env)
            except subprocess.TimeoutExpired:
                errs.append("program timed out")
                return self.record(name, errs, f)
            if p.returncode != 0:
                errs.append(f"program exited {p.returncode} (stderr: {p.stderr.strip()[:300]}; "
                            f"stdout tail: {p.stdout[-300:]!r})")
                return self.record(name, errs, f)
            lines = p.stdout.splitlines()
            if len(lines) != len(EXPECT_LINES):
                errs.append(f"{len(lines)} output lines, expected {len(EXPECT_LINES)}: {p.stdout[:800]!r}")
                return self.record(name, errs, f)
            for got, want in zip(lines, EXPECT_LINES):
                if want is not None and got != want:
                    errs.append(f"output line {got!r}, expected {want!r}")
            m = re.fullmatch(r"addr=(0x[0-9a-f]+|0)", lines[EXPECT_LINES.index(None)])
            sym = self.nm_value(path, "g_val")
            if not m or sym is None:
                errs.append("cannot compare the runtime address of g_val with its symbol value")
            else:
                base = int(m.group(1), 16) - sym
                f[f"load_base_run{attempt}"] = hex(base)
                if want_pie and base == 0:
                    errs.append("PIE image ran at its link-time address (load base 0): not relocated")
                if not want_pie and base != 0:
                    errs.append(f"non-PIE image ran at load base {base:#x}")
            if errs:
                break
        self.record(name, errs, f)

    def check_shared(self) -> None:
        name = "shared"
        errs = self.compile(["-shared", "-fPIC", "lib.c", "-o", "libcheck.so"])
        if errs:
            return self.record(name, errs)
        path = os.path.join(self.work, "libcheck.so")
        try:
            f = self.elf_facts(path)
            dsyms = self.readelf("--dyn-syms", path)
        except RuntimeError as ex:
            return self.record(name, [str(ex)])
        if f["type"] != "DYN":
            errs.append(f"ELF type {f['type']}, expected DYN")
        if not f["dynamic"]:
            errs.append("no PT_DYNAMIC")
        if f["interp"]:
            errs.append("shared object has PT_INTERP")
        if f["textrel"]:
            errs.append("has TEXTREL")
        for sym in ("lib_add", "lib_get", "lib_counter"):
            if not re.search(rf"\s{sym}$", dsyms, re.M):
                errs.append(f"{sym} missing from .dynsym")
        if not errs:
            try:
                import ctypes
                lib = ctypes.CDLL(path)
                if lib.lib_add(2, 3) != 5:
                    errs.append("lib_add(2, 3) != 5")
                if lib.lib_get() != 41:
                    errs.append(f"lib_get() = {lib.lib_get()}, expected 41")
                if ctypes.c_int.in_dll(lib, "lib_counter").value != 40:
                    errs.append("lib_counter != 40")
            except OSError as ex:
                errs.append(f"ctypes could not load the shared object: {ex}")
        self.record(name, errs, f)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--cc", required=True, help="path to the c23cc compiler driver to test")
    ap.add_argument("--sysroot", help="pass --sysroot=DIR to every compile and link")
    ap.add_argument("--keep", action="store_true", help="keep the temporary directory")
    ap.add_argument("--json", metavar="FILE", help="also write the results as JSON to FILE")
    args = ap.parse_args()

    cc = shutil.which(args.cc) or args.cc
    if not (os.path.isfile(cc) and os.access(cc, os.X_OK)):
        print(f"check_static_pie: compiler not found or not executable: {args.cc}", file=sys.stderr)
        return 2
    cc = os.path.abspath(cc)
    sysroot = os.path.abspath(args.sysroot) if args.sysroot else None
    for tool in ("readelf", "nm"):
        if shutil.which(tool) is None:
            print(f"check_static_pie: `{tool}` (binutils) is required", file=sys.stderr)
            return 2

    work = tempfile.mkdtemp(prefix="check_static_pie.")
    try:
        for fname, text in (("main.c", MAIN_C), ("aux.c", AUX_C), ("lib.c", LIB_C)):
            with open(os.path.join(work, fname), "w") as fh:
                fh.write(text)
        c = Checker(cc, sysroot, work)
        c.check_exe("default", [["main.c", "aux.c", "-o", "t_default"]], "t_default", want_pie=False)
        c.check_exe("pie", [["-fPIE", "-pie", "main.c", "aux.c", "-o", "t_pie"]], "t_pie", want_pie=True)
        c.check_exe("pie-O2", [["-O2", "-fPIE", "-pie", "main.c", "aux.c", "-o", "t_pie_o2"]], "t_pie_o2",
                    want_pie=True)
        c.check_exe("pie-split", [["-fPIE", "-c", "main.c", "-o", "main.o"],
                                  ["-fPIE", "-c", "aux.c", "-o", "aux.o"],
                                  ["-pie", "main.o", "aux.o", "-o", "t_pie_split"]], "t_pie_split", want_pie=True)
        c.check_exe("fpie-nolink", [["-fPIE", "main.c", "aux.c", "-o", "t_fpie"]], "t_fpie", want_pie=False)
        c.check_shared()
        ok = all(r["ok"] for r in c.results)
        summary = {"ok": ok, "cc": cc, "sysroot": sysroot, "workdir": work if args.keep else None,
                   "checks": c.results}
        if args.json:
            with open(args.json, "w") as fh:
                json.dump(summary, fh, indent=1)
        print(json.dumps({"ok": ok, "passed": sum(r["ok"] for r in c.results), "total": len(c.results)}))
        return 0 if ok else 1
    finally:
        if not args.keep:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
