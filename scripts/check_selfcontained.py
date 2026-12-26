#!/usr/bin/env python3
"""Self-containment check. LOCKED (Leader-owned).
1. audit: no process spawning in the compiler sources (scripts/audit_lean.py covers IO.Process).
2. compile+link every tests/c/smoke test with an EMPTY PATH (no cc/as/ld reachable) using c23cc.
3. every produced executable is a static ELF64 ET_EXEC for x86-64 without PT_INTERP / PT_DYNAMIC.
4. the executables run and pass.
"""
from __future__ import annotations

import json
import struct
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, c23cc_path, run  # noqa: E402
from run_tests import parse_meta  # noqa: E402


def elf_info(path: Path) -> dict:
    b = path.read_bytes()
    if b[:4] != b"\x7fELF" or b[4] != 2:
        return {"elf64": False}
    e_type, e_machine = struct.unpack_from("<HH", b, 16)
    phoff = struct.unpack_from("<Q", b, 32)[0]
    phentsize, phnum = struct.unpack_from("<HH", b, 54)
    types = [struct.unpack_from("<I", b, phoff + i * phentsize)[0] for i in range(phnum)]
    return {"elf64": True, "type": e_type, "machine": e_machine, "pt_interp": 3 in types, "pt_dynamic": 2 in types}


def main() -> int:
    rc, out, _ = run([sys.executable, "scripts/audit_lean.py"])
    results = {"audit_ok": rc == 0, "programs": []}
    ok = rc == 0
    env = {"PATH": "", "HOME": str(Path.home())}
    for src in sorted((ROOT / "tests" / "c" / "smoke").glob("*.c")):
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "a.out"
            rc, so, se = run([str(c23cc_path()), "--sysroot=" + str(ROOT / "build" / "sysroot"), str(src), "-o", str(exe)], env=env, timeout=300)
            r = {"test": src.name, "compiled_with_empty_PATH": rc == 0}
            if rc == 0:
                info = elf_info(exe)
                r.update(info)
                good_elf = info.get("elf64") and info["type"] == 2 and info["machine"] == 62 and not info["pt_interp"] and not info["pt_dynamic"]
                rc2, so2, _ = run([str(exe)], env=env, timeout=30)
                exp = src.with_suffix(".expected")
                expected = exp.read_text() if exp.exists() else ""
                r["runs_ok"] = rc2 == int(parse_meta(src).get("EXIT", "0")) and so2 == expected
                r["static_elf"] = bool(good_elf)
                ok = ok and good_elf and r["runs_ok"]
            else:
                r["error"] = (se or so)[-500:]
                ok = False
            results["programs"].append(r)
    results["selfcontained_ok"] = ok
    print(json.dumps(results, indent=1))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
