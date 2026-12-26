#!/usr/bin/env python3
"""Static audit of Lean sources (anti-cheat + self-containment). LOCKED (Leader-owned).
Fails on: sorry, admit, native_decide, axiom declarations, unsafe, @[extern], implemented_by,
`set_option debug.skipKernelTC`, process spawning (IO.Process) anywhere in the compiler
(C23/, Main.lean, ArMain.lean, Tests/), and `partial def` in files listed in tasks_manifest
"_no_partial" (verified modules).
Usage: audit_lean.py [--root DIR]
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, strip_lean_comments_strings  # noqa: E402

FORBIDDEN = [
    (re.compile(r"\bsorry\b"), "sorry"),
    (re.compile(r"\badmit\b"), "admit"),
    (re.compile(r"\bnative_decide\b"), "native_decide"),
    (re.compile(r"(^|\n)\s*(private\s+|protected\s+)?axiom\b"), "axiom declaration"),
    (re.compile(r"\bunsafe\b"), "unsafe"),
    (re.compile(r"@\[\s*extern"), "@[extern]"),
    (re.compile(r"\bimplemented_by\b"), "implemented_by"),
    (re.compile(r"debug\.skipKernelTC"), "skipKernelTC"),
    (re.compile(r"\bIO\.Process\b|\bProcess\.spawn\b|\bProcess\.output\b"), "process spawning (toolchain must be self-contained)"),
]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=str(ROOT))
    a = ap.parse_args()
    root = Path(a.root)
    no_partial = []
    man = root / "tasks_manifest.json"
    if man.exists():
        no_partial = json.loads(man.read_text()).get("_no_partial", [])
    files = [p for p in root.rglob("*.lean") if ".lake" not in p.parts]
    problems = []
    for p in files:
        rel = str(p.relative_to(root))
        src = strip_lean_comments_strings(p.read_text(errors="replace"))
        for rx, what in FORBIDDEN:
            if rx.search(src):
                problems.append({"file": rel, "problem": what})
        if rel in no_partial and re.search(r"\bpartial\s+def\b", src):
            problems.append({"file": rel, "problem": "partial def in a verified module"})
    for pr in problems:
        print("AUDIT: %s: %s" % (pr["file"], pr["problem"]))
    print(json.dumps({"audit_ok": not problems, "files": len(files), "problems": len(problems)}))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
