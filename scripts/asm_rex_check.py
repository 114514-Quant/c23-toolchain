#!/usr/bin/env python3
"""asm_rex_check.py — assembler encoding gate (task PH2-FIX-ASM-REX, cmd `asm-rex-vs-clang`).

Checks the toolchain assembler's x86-64 encoding of memory-operand instructions against
the clang integrated assembler (the Lean toolchain's bundled clang), instruction by
instruction:

  1. Encoding matrix: every memory-operand instruction template (x87 fld/fst/fstp/fild/
     fist/fisttp/fnstcw/fldcw, SSE movss/movsd/movaps/ucomis/cvt, integer mov/lea/alu/
     shift/setcc/cmovcc/push/call/jmp/lock atomics) x every addressing form — 16 base
     registers (including the special %rsp/%rbp/%r12/%r13 encodings) at two displacements,
     plus r8-r15 as the index register — the concatenated .text bytes of both assemblers
     must be identical.
  2. Relocation tables: symbolic operands (GOTPCREL on local and global symbols, PLT32,
     TPOFF32, GOTTPOFF, PC32, direct call) — the `readelf -r` output (offset, type,
     symbol, addend) must be identical, not just the .text bytes.  In particular a
     GOTPCREL against a *local* symbol must keep the symbol name (never be rewritten to
     the section symbol: the addend applies to the GOT slot, not to the symbol's section).
  3. A GOTPCREL-to-local-symbol object linked by the toolchain's ld.lld into a shared
     library, loaded through python ctypes: the function must return the string byte.

Exit status 0 = all checks passed; failures are reported on stderr.
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
from c23common import lean_toolchain_dir  # noqa: E402

C23CC = ROOT / ".lake" / "build" / "bin" / "c23cc"


def tool(name: str) -> Path:
    td = lean_toolchain_dir()
    p = (td / "bin" / name) if td else None
    if not p or not p.exists():
        # fall back to PATH
        w = subprocess.run(["sh", "-c", "command -v " + name], capture_output=True, text=True)
        if w.returncode != 0 or not w.stdout.strip():
            print("asm-rex-vs-clang: cannot find %s" % name, file=sys.stderr)
            sys.exit(2)
        return Path(w.stdout.strip())
    return p


CLANG = tool("clang")
LD_LLD = tool("ld.lld")

# ---------------------------------------------------------------------------
# 1. encoding matrix
# ---------------------------------------------------------------------------

# Memory-operand instruction templates; `{a}` is the addressing form.
TEMPLATES = [
    # x87 memory forms (the ELEC-615 bug: REX lost for r8-r15 base/index)
    "flds {a}", "fldl {a}", "fldt {a}",
    "fstps {a}", "fstpl {a}", "fstpt {a}",
    "filds {a}", "fildl {a}", "fildll {a}",
    "fistps {a}", "fistpl {a}", "fistpq {a}", "fistpll {a}",
    "fisttps {a}", "fisttpl {a}", "fisttpq {a}", "fisttpll {a}",
    "fnstcw {a}", "fldcw {a}",
    # x87 with explicit st() register operand
    "fld %st(0)",
    # SSE scalar memory forms
    "movss {a}, %xmm0", "movss %xmm0, {a}",
    "movsd {a}, %xmm0", "movsd %xmm0, {a}",
    "movaps {a}, %xmm0", "movaps %xmm0, {a}",
    "addss {a}, %xmm0", "addsd {a}, %xmm0",
    "ucomiss {a}, %xmm0", "ucomisd {a}, %xmm0",
    "cvtsi2ssl {a}, %xmm0", "cvtsi2sdq {a}, %xmm0",
    "cvttss2si {a}, %rax", "cvttss2sil {a}, %eax",
    "cvttsd2si {a}, %rax", "cvttsd2sil {a}, %eax",
    "movd {a}, %xmm0", "movd %xmm0, {a}",
    "movq {a}, %xmm0", "movq %xmm0, {a}",
    # integer moves (all widths, both directions, REX.B reg forms)
    "movb {a}, %al", "movb %al, {a}",
    "movw {a}, %ax", "movw %ax, {a}",
    "movl {a}, %eax", "movl %eax, {a}",
    "movq {a}, %rax", "movq %rax, {a}",
    "movq {a}, %r15", "movq %r15, {a}",
    "movzbl {a}, %eax", "movzwl {a}, %eax", "movslq {a}, %rax",
    "movsbl {a}, %eax",
    # lea / alu / unary / shift / cmp
    "lea {a}, %rax", "leaq {a}, %r15",
    "addq {a}, %rax", "subl {a}, %eax", "andw {a}, %ax", "orb {a}, %al",
    "cmpq {a}, %rax", "cmpb $5, {a}",
    "imull {a}, %eax", "idivl {a}", "divq {a}",
    "incq {a}", "decl {a}", "negq {a}", "notb {a}",
    "shlq $1, {a}", "shrb $1, {a}", "sarw $1, {a}",
    "testb %al, {a}", "testq %rax, {a}",
    "sete {a}", "setne {a}",
    "cmovneq {a}, %rax", "cmovnel {a}, %eax", "cmovae {a}, %r14",
    # stack / control / atomics
    "pushq {a}", "call *{a}", "jmp *{a}",
    "lock addl $1, {a}", "lock incq {a}",
    "xchgl %eax, {a}", "cmpxchgq %rax, {a}",
]

BASES = ["%rax", "%rbx", "%rcx", "%rdx", "%rsi", "%rdi", "%rbp", "%rsp",
         "%r8", "%r9", "%r10", "%r11", "%r12", "%r13", "%r14", "%r15"]
INDEXES = ["%r8", "%r9", "%r10", "%r11", "%r12", "%r13", "%r14", "%r15"]


def forms():
    out = []
    for d in ("0", "8"):
        for b in BASES:
            out.append("%s(%s)" % (d, b))
    for i in INDEXES:
        out.append("0(%%rax,%s)" % i)
        out.append("0(%%r12,%s)" % i)
    return out


def matrix_source():
    lines = [".text"]
    for f in forms():
        for t in TEMPLATES:
            lines.append(t.format(a=f))
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# 2. relocation tables
# ---------------------------------------------------------------------------

RELOC_SOURCE = """\
.data
symd:   .quad 1
symd2:  .quad 2
locd:   .quad 3
.text
.globl globfn
globfn:
  movq symd@GOTPCREL(%rip), %rax
  movq locd@GOTPCREL(%rip), %rax
  movq symd2@GOTPCREL(%rip), %r15
  movl symd(%rip), %eax
  movq symd, %rcx
  lea symd+4(%rip), %rdi
  lea locd(%rip), %rdi
  call extfn@PLT
  call globfn
  movq symd+8, %r8
  .quad symd
  .long symd
  .quad symd+8
"""

# TLS relocations are checked on the relocation table only: clang's integrated
# assembler encodes the `$`-less `mov sym@tpoff, %r` idiom as a *load* while this
# toolchain (like GNU as with `$sym@tpoff`) uses the immediate form C7 /0 imm32,
# and clang rewrites TLS relocs on *local* symbols to the section symbol while
# GNU as (and this toolchain, per the ELEC-615 requirement) keep the original
# symbol.  Using a global symbol makes the symbol handling directly comparable.
TLS_SRC = """\
.data
.globl tlsym
tlsym:  .quad 5
.text
  movl tlsym@tpoff, %eax
  movq tlsym@gottpoff(%rip), %rax
"""


def readelf_r(path: Path) -> str:  # noqa: F821
    """Normalized relocation table: 'offset type symbol addend' per line.

    The symbol-table index and the symbol value columns are dropped: they
    depend on the assembler's internal symbol ordering, not on semantics.
    """
    out = subprocess.run(["readelf", "-r", str(path)], capture_output=True, text=True)
    if out.returncode != 0:
        return "READELF-FAILED: " + out.stderr
    lines = []
    for ln in out.stdout.splitlines():
        s = " ".join(ln.strip().split())
        if not s or s.startswith("Relocation section") or "readelf" in s \
                or s.startswith("Section") or "'s offset" in s:
            continue
        t = s.split()
        if len(t) >= 5:
            lines.append(" ".join([t[0], t[2]] + t[4:]))
        else:
            lines.append(s)
    return "\n".join(lines)


def assemble(src: str, cc, out: Path, work: Path) -> str:
    s = work / ("in-%s.s" % out.stem)
    s.write_text(src)
    r = subprocess.run([str(cc), "-c", "-o", str(out), str(s)],
                       capture_output=True, text=True, timeout=300)
    if r.returncode != 0:
        return "ASSEMBLY FAILED (%s): %s%s" % (cc.name, r.stderr[-800:], r.stdout[-200:])
    return ""


def text_bytes(obj: Path) -> bytes:
    with tempfile.TemporaryDirectory() as td:
        raw = Path(td) / "raw.bin"
        r = subprocess.run(["objcopy", "-O", "binary", "--only-section=.text",
                            str(obj), str(raw)], capture_output=True, text=True)
        if r.returncode != 0:
            return b"OBJCOPY-FAILED"
        return raw.read_bytes()


def main() -> int:
    if not C23CC.exists():
        print("asm-rex-vs-clang: %s not found (run lake build)" % C23CC, file=sys.stderr)
        return 2
    failures = []
    n_cases = 0
    with tempfile.TemporaryDirectory() as td:
        work = Path(td)

        # --- 1+2: whole-matrix byte comparison, then relocation tables
        src = matrix_source() + "\n" + RELOC_SOURCE
        err_a = assemble(src, C23CC, work / "a.o", work)
        err_b = assemble(src, CLANG, work / "b.o", work)
        if err_a:
            failures.append("c23cc rejected the combined matrix source:\n" + err_a)
        elif err_b:
            failures.append("clang rejected the combined matrix source:\n" + err_b)
        else:
            ta, tb = text_bytes(work / "a.o"), text_bytes(work / "b.o")
            if ta != tb:
                # bisect: report every template x form that differs
                for f in forms():
                    for t in TEMPLATES:
                        one = ".text\n" + t.format(a=f) + "\n" + RELOC_SOURCE
                        e1 = assemble(one, C23CC, work / "c.o", work)
                        e2 = assemble(one, CLANG, work / "d.o", work)
                        n_cases += 1
                        if e1 or e2 or text_bytes(work / "c.o") != text_bytes(work / "d.o"):
                            n_cases -= 1
                            failures.append("MISMATCH: %s (form %s)\n  c23cc: %s\n  clang: %s"
                                            % (t, f, e1 or "ok", e2 or "ok"))
            else:
                n_cases += len(TEMPLATES) * len(forms())
            ra, rb = readelf_r(work / "a.o"), readelf_r(work / "b.o")
            if ra != rb:
                la, lb = ra.splitlines(), rb.splitlines()
                diff = [ "+ " + x for x in la if x not in lb ] + [ "- " + x for x in lb if x not in la ]
                failures.append("RELOCATION TABLE MISMATCH (c23cc vs clang):\n" + "\n".join(diff[:40]))
            else:
                n_cases += ra.count("\n") + 1

            # --- 2b: TLS relocation table (symbol must be kept, not rewritten)
            tlsobj = work / "tls.o"
            tlssrc = work / "tls.s"
            tlssrc.write_text(TLS_SRC)
            e1 = assemble(TLS_SRC, C23CC, tlsobj, work)
            e2 = assemble(TLS_SRC, CLANG, work / "tlsb.o", work)
            if e1 or e2:
                failures.append("TLS reloc source rejected:\n%s%s" % (e1, e2))
            else:
                # instruction encodings differ by design here (immediate vs load
                # form of `mov sym@tpoff, %r`), so compare kind/symbol/addend only
                ra, rb = readelf_r(tlsobj), readelf_r(work / "tlsb.o")
                la0, lb0 = ra.splitlines(), rb.splitlines()
                ra = "\n".join(" ".join(x.split()[1:]) for x in la0)
                rb = "\n".join(" ".join(x.split()[1:]) for x in lb0)
                if ra != rb:
                    la, lb = ra.splitlines(), rb.splitlines()
                    diff = ["+ " + x for x in la if x not in lb] \
                         + ["- " + x for x in lb if x not in la]
                    failures.append("TLS RELOCATION TABLE MISMATCH:\n" + "\n".join(diff[:20]))
                elif "tlsym" not in ra:
                    failures.append("TLS relocs lost the original symbol:\n" + ra)
                else:
                    n_cases += ra.count("\n") + 1

        # --- 3: end-to-end GOTPCREL(local string) -> ld.lld -shared -> ctypes
        libsrc = """\
.text
.globl asmrex_peek
asmrex_peek:
  movq asmrex_msg@GOTPCREL(%rip), %rax
  movzbl (%rax), %eax
  ret
.section .rodata
asmrex_msg: .asciz "R"
"""
        so = work / "libasmrex.so"
        o = work / "asmrex.o"
        sfile = work / "asmrex.s"
        sfile.write_text(libsrc)
        r = subprocess.run([str(C23CC), "-c", "-o", str(o), str(sfile)],
                           capture_output=True, text=True, timeout=300)
        if r.returncode != 0:
            failures.append("end-to-end: c23cc -c failed: " + (r.stderr or r.stdout)[-500:])
        else:
            r = subprocess.run([str(LD_LLD), "-shared", "-o", str(so), str(o)],
                               capture_output=True, text=True, timeout=300)
            if r.returncode != 0:
                failures.append("end-to-end: ld.lld -shared failed: " + (r.stderr or r.stdout)[-500:])
            else:
                import ctypes
                lib = ctypes.CDLL(str(so))
                lib.asmrex_peek.restype = ctypes.c_int
                got = lib.asmrex_peek()
                if got != ord("R"):
                    failures.append("end-to-end: asmrex_peek() = %d, expected %d" % (got, ord("R")))
                else:
                    n_cases += 1

    if failures:
        for f in failures:
            print(f, file=sys.stderr)
        print("asm-rex-vs-clang: %d failure(s)" % len(failures), file=sys.stderr)
        return 1
    print("asm-rex-vs-clang: OK (%d instruction encodings + relocation tables + shared-library "
          "GOTPCREL end-to-end match clang)" % (n_cases if n_cases else 0))
    return 0


if __name__ == "__main__":
    sys.exit(main())
