#!/usr/bin/env python3
"""Check the expected bytes of `enc "<att>" (...) "<hex>"` vectors in Tests/Unit/X86*.lean against
GNU as (if installed). LOCKED (Leader-owned). Exit 1 on any mismatch, 0 otherwise (prints a
JSON summary; reports `skipped` if `as` is unavailable)."""
from __future__ import annotations

import json
import re
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, run  # noqa: E402

VEC = re.compile(r'enc\s+"((?:\\.|[^"\\])*)"\s+.*?"([0-9a-fA-F ]*)"\s*,?\s*$', re.M)


def main() -> int:
    if not shutil.which("as") or not shutil.which("objcopy"):
        print(json.dumps({"skipped": "GNU as/objcopy not installed"}))
        return 0
    vecs = []
    for f in sorted((ROOT / "Tests" / "Unit").glob("X86*.lean")):
        for m in VEC.finditer(f.read_text()):
            vecs.append((f.name, m.group(1).replace('\\"', '"'), m.group(2).lower().split()))
    bad = []
    with tempfile.TemporaryDirectory() as tmp:
        for (fname, att, hexes) in vecs:
            s = Path(tmp) / "v.s"
            s.write_text(".text\n" + att + "\n")
            rc, so, se = run(["as", "--64", "-o", str(Path(tmp) / "v.o"), str(s)])
            if rc != 0:
                bad.append({"vector": att, "error": "GNU as rejects: " + se.strip()[:200]})
                continue
            run(["objcopy", "-O", "binary", "-j", ".text", str(Path(tmp) / "v.o"), str(Path(tmp) / "v.bin")])
            got = ["%02x" % b for b in (Path(tmp) / "v.bin").read_bytes()]
            if got != hexes:
                bad.append({"vector": att, "expected_in_test": " ".join(hexes), "gnu_as": " ".join(got)})
    for b in bad:
        print("MISMATCH", json.dumps(b))
    print(json.dumps({"vectors": len(vecs), "mismatches": len(bad)}))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
