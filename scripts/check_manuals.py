#!/usr/bin/env python3
"""check_manuals.py — build and cross-check the English and Chinese manuals (ELEC-500).
LOCKED (Leader-owned).

    python3 scripts/check_manuals.py [--en-only] [--json FILE]

It builds each manual the same way the GitHub Pages and prerelease workflows do: makeinfo
--html (split) into a temporary site directory, makeinfo --no-split for Info, and groff for
the man pages. Then it checks:
  build    makeinfo info + html for doc/c23.texi (and doc/zh_CN/c23.texi unless --en-only)
           exit 0 and print nothing on stderr (no warnings, no errors).
  man      each doc/*.1 (and doc/zh_CN/*.1) passes `groff -man -Tutf8 -ww -W break -z` with no
           output, and `groff -mandoc -Thtml` exits 0 when groff's html device is installed
           (the JSON detail records whether it was).
  pages    Getting-Started.html and index.html exist in each HTML site, and the two sites
           have the same set of page file names (node names stay in English, so every
           English page has a Chinese page with the same name).
  files    every doc/*.texi and doc/*.1 has a doc/zh_CN/ file with the same name, and
           doc/zh_CN/ has no .texi or .1 file without an English original.
  nodes    for each file pair the @node sequence is identical.
  master   doc/zh_CN/c23.texi declares `@documentencoding UTF-8` and
           `@documentlanguage zh_CN`, and includes the same files in the same order as
           doc/c23.texi.
  manopts  each Chinese man page mentions the same set of option names (\\-x / \\fB-x...)
           as its English original.
Exit status 0 = all checks passed, 1 = a check failed, 2 = a required tool (makeinfo,
groff) is missing. A missing tool is never treated as a pass.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOC = ROOT / "doc"
ZH = DOC / "zh_CN"
NODE_RE = re.compile(r"^@node\s+(.+?)\s*$", re.M)
INCLUDE_RE = re.compile(r"^@include\s+(\S+)\s*$", re.M)
OPT_RE = re.compile(r"(?<![\w\\-])\\?-\\?-?[A-Za-z][A-Za-z0-9_+=,.\\-]*")


class Report:
    def __init__(self) -> None:
        self.results: list[dict] = []

    def add(self, check: str, errs: list[str], detail=None) -> None:
        self.results.append({"check": check, "ok": not errs, "errors": errs,
                             **({"detail": detail} if detail is not None else {})})
        tag = "PASS" if not errs else "FAIL"
        print(f"[{tag}] {check}" + ("" if not errs else ":\n    " + "\n    ".join(errs[:40])), flush=True)


def run(cmd: list[str], cwd: Path | None = None) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, timeout=900)


def build(rep: Report, lang: str, master: Path, tmp: Path) -> Path | None:
    errs = []
    site = tmp / f"site-{lang}"
    p = run(["makeinfo", "--html", "-o", str(site), str(master)], cwd=ROOT)
    if p.returncode != 0 or p.stderr.strip():
        errs.append(f"makeinfo --html {master.relative_to(ROOT)} (rc={p.returncode}): "
                    + " | ".join(p.stderr.strip().splitlines()[:30]))
    p = run(["makeinfo", "--no-split", "-o", str(tmp / f"c23-{lang}.info"), str(master)], cwd=ROOT)
    if p.returncode != 0 or p.stderr.strip():
        errs.append(f"makeinfo --no-split {master.relative_to(ROOT)} (rc={p.returncode}): "
                    + " | ".join(p.stderr.strip().splitlines()[:30]))
    rep.add(f"build:{lang}", errs)
    return site if site.is_dir() else None


def check_man(rep: Report, pages: list[Path], tmp: Path) -> None:
    errs = []
    html = run(["groff", "-Thtml", "-z", "/dev/null"]).returncode == 0
    for m in pages:
        rel = m.relative_to(ROOT)
        # -W break: Chinese text has no spaces to break at (same rule as check_zh_doc.py)
        p = run(["groff", "-K", "utf8", "-man", "-Tutf8", "-ww", "-W", "break", "-z", str(m)])
        if p.returncode != 0 or p.stderr.strip():
            errs.append(f"{rel}: groff -ww (rc={p.returncode}): {p.stderr.strip()[:300]}")
        if html:
            p = run(["groff", "-k", "-mandoc", "-Thtml", str(m)])
            if p.returncode != 0:
                errs.append(f"{rel}: groff -Thtml rc={p.returncode}: {p.stderr.strip()[:300]}")
    rep.add("man", errs, {"pages": [str(m.relative_to(ROOT)) for m in pages],
                          "html_device": html or "not installed (groff -Thtml step skipped)"})


def man_options(text: str) -> set[str]:
    opts = set()
    for line in text.splitlines():
        if line.startswith(".\\\""):
            continue
        for tok in re.findall(r"\\-\\?-?[A-Za-z][A-Za-z0-9_+=.\\-]*", line):
            opts.add(tok.replace("\\-", "-").rstrip(".,"))
    return opts


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--en-only", action="store_true",
                    help="check only the English manual (before doc/zh_CN/c23.texi exists)")
    ap.add_argument("--json", metavar="FILE", help="also write the results as JSON to FILE")
    args = ap.parse_args()
    for tool in ("makeinfo", "groff"):
        if shutil.which(tool) is None:
            print(f"check_manuals: `{tool}` is required and was not found", file=sys.stderr)
            return 2

    rep = Report()
    en_master = DOC / "c23.texi"
    zh_master = ZH / "c23.texi"
    with_zh = not args.en_only
    if with_zh and not zh_master.exists():
        rep.add("master:zh_CN", ["doc/zh_CN/c23.texi does not exist (use --en-only before the Chinese master is merged)"])
        with_zh = False

    with tempfile.TemporaryDirectory(prefix="check_manuals.") as td:
        tmp = Path(td)
        sites = {"en": build(rep, "en", en_master, tmp)}
        if with_zh:
            sites["zh_CN"] = build(rep, "zh_CN", zh_master, tmp)

        en_man = sorted(DOC.glob("*.1"))
        zh_man = sorted(ZH.glob("*.1")) if with_zh else []
        check_man(rep, en_man + zh_man, tmp)

        errs = []
        names = {}
        for lang, site in sites.items():
            if site is None:
                errs.append(f"{lang}: no HTML site was produced")
                continue
            names[lang] = {p.name for p in site.glob("*.html")}
            for req in ("index.html", "Getting-Started.html"):
                if req not in names[lang]:
                    errs.append(f"{lang}: {req} missing from the HTML site")
        if with_zh and len(names) == 2:
            only_en = sorted(names["en"] - names["zh_CN"])
            only_zh = sorted(names["zh_CN"] - names["en"])
            if only_en:
                errs.append(f"pages only in English ({len(only_en)}): {only_en[:20]}")
            if only_zh:
                errs.append(f"pages only in Chinese ({len(only_zh)}): {only_zh[:20]}")
        rep.add("pages", errs, {k: len(v) for k, v in names.items()})

        if with_zh:
            en_files = {p.name for p in DOC.glob("*.texi")} | {p.name for p in DOC.glob("*.1")}
            zh_files = {p.name for p in ZH.glob("*.texi")} | {p.name for p in ZH.glob("*.1")}
            errs = [f"no Chinese counterpart: doc/zh_CN/{n}" for n in sorted(en_files - zh_files)]
            errs += [f"no English original: doc/zh_CN/{n}" for n in sorted(zh_files - en_files)]
            rep.add("files", errs, {"en": len(en_files), "zh_CN": len(zh_files)})

            errs = []
            for n in sorted(en_files & zh_files):
                if not n.endswith(".texi"):
                    continue
                a = NODE_RE.findall((DOC / n).read_text(encoding="utf-8"))
                try:
                    b = NODE_RE.findall((ZH / n).read_text(encoding="utf-8"))
                except UnicodeDecodeError:
                    errs.append(f"doc/zh_CN/{n}: not valid UTF-8")
                    continue
                if a != b:
                    diff = [f"{x!r} vs {y!r}" for x, y in zip(a, b) if x != y][:3]
                    errs.append(f"{n}: @node sequence differs (en {len(a)}, zh {len(b)}) {diff}")
            rep.add("nodes", errs)

            errs = []
            zt = zh_master.read_text(encoding="utf-8")
            if not re.search(r"^@documentencoding\s+UTF-8\s*$", zt, re.M):
                errs.append("doc/zh_CN/c23.texi lacks `@documentencoding UTF-8`")
            if not re.search(r"^@documentlanguage\s+zh_CN\s*$", zt, re.M):
                errs.append("doc/zh_CN/c23.texi lacks `@documentlanguage zh_CN`")
            ei = INCLUDE_RE.findall(en_master.read_text(encoding="utf-8"))
            zi = INCLUDE_RE.findall(zt)
            if ei != zi:
                errs.append(f"@include lists differ: only en {sorted(set(ei) - set(zi))}, "
                            f"only zh {sorted(set(zi) - set(ei))}, same set but different order: {set(ei) == set(zi)}")
            rep.add("master", errs)

            errs = []
            for m in en_man:
                z = ZH / m.name
                if not z.exists():
                    continue
                a = man_options(m.read_text(encoding="utf-8"))
                b = man_options(z.read_text(encoding="utf-8"))
                if a - b:
                    errs.append(f"{m.name}: options missing from the Chinese page: {sorted(a - b)[:30]}")
                if b - a:
                    errs.append(f"{m.name}: options only in the Chinese page: {sorted(b - a)[:30]}")
            rep.add("manopts", errs)

    ok = all(r["ok"] for r in rep.results)
    if args.json:
        Path(args.json).write_text(json.dumps({"ok": ok, "checks": rep.results}, ensure_ascii=False, indent=1))
    print(json.dumps({"ok": ok, "passed": sum(r["ok"] for r in rep.results), "total": len(rep.results)}))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
