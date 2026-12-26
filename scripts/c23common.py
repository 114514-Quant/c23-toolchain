"""Shared helpers for lean-c23 scripts (Python >= 3.9, standard library only). LOCKED (Leader-owned)."""
from __future__ import annotations

import fnmatch
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
from pathlib import Path
from typing import Dict, List, Optional

ROOT = Path(__file__).resolve().parent.parent
MANIFEST = ROOT / "tasks_manifest.json"
LOCKFILE = ROOT / "specs.lock.json"


def elan_bin() -> str:
    return str(Path.home() / ".elan" / "bin")


def lean_toolchain_dir() -> Optional[Path]:
    """Directory of the Lean toolchain (contains bin/clang, bin/ld.lld, bin/llvm-ar)."""
    env = os.environ.get("C23_LEAN_TOOLCHAIN")
    if env and Path(env, "bin", "lean").exists():
        return Path(env)
    lean = shutil.which("lean")
    if lean:
        try:
            out = subprocess.run(["lean", "--print-prefix"], capture_output=True, text=True, timeout=60)
            p = Path(out.stdout.strip())
            if (p / "bin" / "lean").exists():
                return p
        except Exception:
            pass
    cands = sorted(Path.home().glob(".elan/toolchains/leanprover--lean4---v4.15.0*"))
    return cands[0] if cands else None


def env_with_lean() -> Dict[str, str]:
    env = dict(os.environ)
    env["PATH"] = elan_bin() + os.pathsep + env.get("PATH", "")
    # shared 8-vCPU runtime (ops 2026-12-15): cap Lean/Lake worker threads unless the caller overrides it
    env.setdefault("LEAN_NUM_THREADS", "2")
    return env


def run(cmd, cwd=None, timeout=None, env=None, input_text=None):
    """Run a command; return (returncode, stdout, stderr). Never raises on non-zero exit."""
    try:
        p = subprocess.run(cmd, cwd=cwd or ROOT, capture_output=True, text=True, timeout=timeout,
                           env=env or env_with_lean(), input=input_text, errors="replace")
        return p.returncode, p.stdout, p.stderr
    except subprocess.TimeoutExpired as e:
        out = e.stdout.decode("utf-8", "replace") if isinstance(e.stdout, bytes) else (e.stdout or "")
        return 124, out, "TIMEOUT after %ss" % timeout
    except FileNotFoundError as e:
        return 127, "", str(e)


def load_manifest() -> dict:
    return json.loads(MANIFEST.read_text())


def expand_owned(patterns: List[str], root: Path = ROOT) -> List[str]:
    """Expand owned-file patterns (exact paths, or globs with ** / *) to existing files (relative)."""
    out = []
    for pat in patterns:
        if any(ch in pat for ch in "*?["):
            for p in glob.glob(str(root / pat), recursive=True):
                rel = os.path.relpath(p, root)
                if os.path.isfile(p) and "__pycache__" not in rel and not rel.startswith((".lake/", "build/")):
                    out.append(rel)
        elif (root / pat).is_file():
            out.append(pat)
    return sorted(set(out))


def is_owned(path: str, patterns: List[str]) -> bool:
    for pat in patterns:
        if path == pat or fnmatch.fnmatch(path, pat):
            return True
        if pat.endswith("/**") and path.startswith(pat[:-3] + "/"):
            return True
    return False


def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


_COMMENT_RE = re.compile(r"/-.*?-/|--[^\n]*", re.S)
_STRING_RE = re.compile(r'"(?:\\.|[^"\\])*"')


def strip_lean_comments_strings(src: str) -> str:
    # nested block comments are rare; this is a conservative approximation
    src = _COMMENT_RE.sub(" ", src)
    return _STRING_RE.sub('""', src)


def c23cc_path() -> Path:
    return ROOT / ".lake" / "build" / "bin" / "c23cc"


def write_json(path: Path, obj) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(obj, indent=2, sort_keys=True) + "\n")
