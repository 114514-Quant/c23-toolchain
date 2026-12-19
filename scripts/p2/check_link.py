#!/usr/bin/env python3
"""check_link.py — end-to-end checks of the phase-2 linker (task PH2-LINK-TLS).

Verifies, using GNU as inputs linked with the toolchain's own driver:

  1. A TLS program: `.tdata`/`.tbss` sections merged into a PT_TLS template,
     `R_X86_64_TPOFF32` relocations resolved (variant II, negative offsets),
     and the program reading its TLS variables through `%fs:x@tpoff` runs and
     exits with the sum of the TLS values.
  2. A section-header check: `readelf -lS` on the linked binary shows the
     PT_TLS program header and the expected output sections.
  3. An object with `.debug_line` (assembled with `--gdwarf-5`) links and the
     line-table information survives into the executable (`readelf
     --debug-dump=line` produces readable output).

Exit status 0 = all checks passed; each failing check is reported on stderr.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def find_tool(name: str) -> str:
    p = shutil.which(name)
    if p:
        return p
    raise SystemExit(f"check_link: required tool {name!r} not found on PATH")


def c23cc() -> str:
    p = os.path.join(ROOT, ".lake", "build", "bin", "c23cc")
    if not os.access(p, os.X_OK):
        raise SystemExit("check_link: c23cc not built (run `lake build` first)")
    return p


def check_tls_program(work: str, as_: str, cc: str) -> str:
    """Assemble/link/run a TLS program; returns an error string or ""."""
    src = os.path.join(work, "tls.s")
    obj = os.path.join(work, "tls.o")
    exe = os.path.join(work, "tls")
    text = (
        "\t.text\n"
        "\t.globl _start\n"
        "_start:\n"
        "\t# set %fs base to the end of the TLS template (variant II: the\n"
        "\t# thread pointer points at tls_vaddr + tls_memsz)\n"
        "\tmovl\t$0x1002, %edi          # ARCH_SET_FS\n"
        "\tmovabs\t$TLS_END, %rsi\n"
        "\tmovl\t$158, %eax             # __NR_arch_prctl\n"
        "\tsyscall\n"
        "\tmovl\t%fs:x@tpoff, %edi\n"
        "\taddl\t%fs:z@tpoff, %edi\n"
        "\tmovl\t$60, %eax              # SYS_exit\n"
        "\tmovl\t$60, %eax              # SYS_exit\n"
        "\tsyscall\n"
        "\t.section .tdata,\"awT\",@progbits\n"
        "\t.globl x\n"
        "x:\t.long 40\n"
        "\t.section .tdata2,\"awT\",@progbits\n"
        "\t.globl z\n"
        "z:\t.long 2\n"
        "\t.section .tbss,\"awT\",@nobits\n"
        "\t.globl z2\n"
        "z2:\t.space 4\n"
    )
    with open(src, "w") as f:
        f.write(text.replace("TLS_END", "0x400000"))
    r = subprocess.run([as_, "--64", "-o", obj, src], capture_output=True, text=True)
    if r.returncode:
        return f"as failed: {r.stderr}"
    r = subprocess.run([cc, "-nostdlib", obj, "-o", exe],
                       capture_output=True, text=True, cwd=work)
    if r.returncode:
        return f"link (pass 1) failed: {r.stdout}{r.stderr}"
    r = subprocess.run(["readelf", "-l", exe], capture_output=True, text=True)
    m = re.search(r"\n\s*TLS\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s*\n\s*"
                  r"0x([0-9a-f]+)\s+0x([0-9a-f]+)", r.stdout)
    if not m:
        return "no PT_TLS program header in pass-1 binary"
    vaddr, memsz = int(m.group(2), 16), int(m.group(5), 16)
    # pass 2: real TLS end address, re-assemble, re-link, run
    with open(src, "w") as f:
        f.write(text.replace("TLS_END", hex(vaddr + memsz)))
    r = subprocess.run([as_, "--64", "-o", obj, src], capture_output=True, text=True)
    if r.returncode:
        return f"as (pass 2) failed: {r.stderr}"
    r = subprocess.run([cc, "-nostdlib", obj, "-o", exe],
                       capture_output=True, text=True, cwd=work)
    if r.returncode:
        return f"link (pass 2) failed: {r.stdout}{r.stderr}"
    p = subprocess.run([exe], capture_output=True, text=True, timeout=30)
    if p.returncode != 42:
        return (f"TLS program exited {p.returncode}, expected 42 "
                f"(40 from .tdata + 2 from the second .tdata section)")
    return ""


def check_sections(work: str, as_: str, cc: str) -> str:
    """readelf -lS must show PT_TLS and the output section header table."""
    src = os.path.join(work, "sec.s")
    obj = os.path.join(work, "sec.o")
    exe = os.path.join(work, "sec")
    with open(src, "w") as f:
        f.write(
            "\t.text\n"
            "\t.globl _start\n"
            "_start:\n"
            "\tmovl\t$60, %eax\n"
            "\tmovl\t$0, %edi\n"
            "\tsyscall\n"
            "\t.section .rodata\n"
            "r:\t.asciz \"ro\"\n"
            "\t.section .data\n"
            "d:\t.long 1\n"
            "\t.section .bss\n"
            "b:\t.space 8\n"
            "\t.section .tdata,\"awT\",@progbits\n"
            "t:\t.long 5\n"
            "\t.section .tbss,\"awT\",@nobits\n"
            "tb:\t.space 4\n"
        )
    r = subprocess.run([as_, "--64", "-o", obj, src], capture_output=True, text=True)
    if r.returncode:
        return f"as failed: {r.stderr}"
    r = subprocess.run([cc, "-nostdlib", obj, "-o", exe], capture_output=True, text=True, cwd=work)
    if r.returncode:
        return f"link failed: {r.stdout}{r.stderr}"
    out = subprocess.run(["readelf", "-lS", exe], capture_output=True, text=True).stdout
    phdrs = out.split("Section Headers:", 1)[-1]
    if not re.search(r"\n\s+TLS\b", phdrs):
        return "readelf -l: PT_TLS program header missing"
    for sec in [".text", ".rodata", ".data", ".bss", ".tdata", ".tbss",
                ".symtab", ".strtab", ".shstrtab"]:
        if not re.search(re.escape(sec) + r"\s", out):
            return f"section header table: {sec} missing"
    return ""


def check_debug_line(work: str, as_: str, cc: str) -> str:
    """A .debug_line object must link and the line table must be readable."""
    obj = os.path.join(work, "dbg.o")
    exe = os.path.join(work, "dbg")
    src = os.path.join(work, "dbg.s")
    with open(src, "w") as f:
        f.write(
            "\t.text\n"
            "\t.globl _start\n"
            "_start:\n"
            "\t.file 1 \"dbg.s\"\n"
            "\t.loc 1 1 1\n"
            "\tmovl\t$60, %eax\n"
            "\tmovl\t$7, %edi\n"
            "\tsyscall\n"
        )
    r = subprocess.run([as_, "--64", "--gdwarf-5", "-o", obj, src],
                       capture_output=True, text=True)
    if r.returncode:
        return f"as failed: {r.stderr}"
    r = subprocess.run([cc, "-nostdlib", obj, "-o", exe],
                       capture_output=True, text=True, cwd=work)
    if r.returncode:
        return f"link failed: {r.stdout}{r.stderr}"
    dump = subprocess.run(["readelf", "--debug-dump=decodedline", exe],
                          capture_output=True, text=True)
    if dump.returncode or ".debug_line section" not in dump.stdout or "dbg.s" not in dump.stdout:
        return "readelf --debug-dump=decodedline produced no line table"
    return ""


def main() -> int:
    cc = c23cc()
    as_ = find_tool("as")
    failed = 0
    with tempfile.TemporaryDirectory(prefix="check_link") as work:
        checks = [
            ("TLS program (PT_TLS + TPOFF32) runs", check_tls_program(work, as_, cc)),
            ("readelf -lS shows PT_TLS and section headers", check_sections(work, as_, cc)),
            (".debug_line survives the link", check_debug_line(work, as_, cc)),
        ]
    for name, err in checks:
        if err:
            failed += 1
            print(f"FAIL {name}: {err}", file=sys.stderr)
        else:
            print(f"PASS {name}")
    if failed:
        print(f"check_link: {failed} check(s) failed", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
