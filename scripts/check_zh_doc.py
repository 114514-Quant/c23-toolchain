#!/usr/bin/env python3
"""check_zh_doc.py — verify Chinese manual files under doc/zh_CN/ against the English originals.

Usage: python3 scripts/check_zh_doc.py [--allow-master] doc/zh_CN/<file> ...

Checks for every given file:
  1. `doc/zh_CN/c23.texi` must NOT exist unless `--allow-master` is passed (GitHub Pages
     publishes the Chinese manual as soon as that file appears on main).
  2. File exists, is valid UTF-8, and contains Chinese (CJK) prose.
  3. For `.texi` files (compared against `doc/<basename>`):
       - exact `@node` sequence (node names stay in English so HTML URLs & cross-refs match),
       - exact `@menu` node targets (English node names preserved; descriptions may be Chinese),
       - exact `@opindex` and `@findex` multisets,
       - exact `@deftypefun`/`@deftypefunx`/`@deftypefn`/`@deftypefnx`/`@deftypevr`/
         `@deftypevrx`/`@defmac`/`@defmacx` prototype lines (normalized whitespace),
       - exact `@xref`/`@pxref`/`@ref` target node set (first argument),
       - standalone `makeinfo --no-split --no-validate` and
         `makeinfo --html --no-split --no-validate` with `@documentencoding UTF-8` and
         `@documentlanguage zh_CN` exit 0 with zero `warning:` lines.
  4. For `.1` man pages: `groff -man -Tutf8 -ww -z` exits 0 with zero warnings.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

NODE_RE = re.compile(r"^@node\s+(.+?)\s*$", re.M)
OPINDEX_RE = re.compile(r"^@opindex\s+(.+?)\s*$", re.M)
FINDEX_RE = re.compile(r"^@findex\s+(.+?)\s*$", re.M)
DEF_RE = re.compile(
    r"^@(deftypefunx?|deftypefnx?|deftypevrx?|defmacx?)\s+(.+?)\s*$", re.M
)
XREF_RE = re.compile(r"@(?:p?x)?ref\{([^,}]+)")
CJK_RE = re.compile(r"[\u4e00-\u9fff]")
HEAD_RE = re.compile(r"^@(chapter|section|subsection|subsubsection|unnumbered|appendix)\b")


def norm_ws(s: str) -> str:
    return " ".join(s.split())


def extract_menu_nodes(text: str) -> list[str]:
    nodes: list[str] = []
    in_menu = False
    for line in text.splitlines():
        s = line.strip()
        if s == "@menu":
            in_menu = True
            continue
        if s == "@end menu":
            in_menu = False
            continue
        if not in_menu or not s.startswith("* "):
            continue
        body = s[2:]
        if "::" in body:
            nodes.append(norm_ws(body.split("::", 1)[0]))
        elif ":" in body:
            after = body.split(":", 1)[1].strip()
            target = re.split(r"[.,\t]", after, maxsplit=1)[0]
            nodes.append(norm_ws(target))
    return nodes


def check_makeinfo(zh_path: Path, text: str) -> list[str]:
    mk = shutil.which("makeinfo")
    if mk is None:
        return []
    first_head = ""
    for line in text.splitlines():
        m = HEAD_RE.match(line)
        if m:
            first_head = m.group(1)
            break
    prefix = ""
    if first_head == "section":
        prefix = "@node DummyChap\n@chapter DummyChap\n"
    elif first_head == "subsection":
        prefix = "@node DummyChap\n@chapter DummyChap\n@node DummySec\n@section DummySec\n"
    elif first_head == "subsubsection":
        prefix = (
            "@node DummyChap\n@chapter DummyChap\n"
            "@node DummySec\n@section DummySec\n"
            "@node DummySub\n@subsection DummySub\n"
        )
    errs: list[str] = []
    tmp = Path(tempfile.mkdtemp(prefix="zhdoc-"))
    try:
        wrap = tmp / "wrap.texi"
        wrap.write_text(
            "\\input texinfo\n"
            "@setfilename zhcheck.info\n"
            "@documentencoding UTF-8\n"
            "@documentlanguage zh_CN\n"
            "@settitle 中文手册检查\n"
            "@defcodeindex op\n"
            "@node Top\n"
            "@top 中文手册检查\n"
            + prefix
            + f"@include {zh_path.name}\n"
            + "@bye\n",
            encoding="utf-8",
        )
        for label, extra, out_name in (
            ("makeinfo", [], "out.info"),
            ("makeinfo --html", ["--html"], "out.html"),
        ):
            p = subprocess.run(
                [mk, *extra, "--no-split", "--no-validate", "-I", str(zh_path.parent),
                 str(wrap), "-o", str(tmp / out_name)],
                capture_output=True, text=True, timeout=120,
            )
            log = (p.stdout or "") + "\n" + (p.stderr or "")
            warns = [l for l in log.splitlines() if "warning:" in l]
            if p.returncode != 0 or warns:
                errs.append(f"{label} failed (rc={p.returncode}): {(warns or [log.strip()[-300:]])[:5]}")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    return errs


def check_texi(rel: str) -> list[str]:
    errs: list[str] = []
    zh = ROOT / rel
    en = ROOT / "doc" / zh.name
    if not en.exists():
        return [f"missing English original {en.relative_to(ROOT)}"]
    if not zh.exists():
        return [f"missing Chinese file {rel}"]
    try:
        zh_text = zh.read_text(encoding="utf-8")
    except UnicodeDecodeError as e:
        return [f"not valid UTF-8: {e}"]
    en_text = en.read_text(encoding="utf-8")

    cjk_count = len(CJK_RE.findall(zh_text))
    min_cjk = 30 if len(en_text) >= 500 else 5
    if cjk_count < min_cjk:
        errs.append(f"too few Chinese characters ({cjk_count} < {min_cjk}); appears untranslated")

    en_nodes = [norm_ws(x) for x in NODE_RE.findall(en_text)]
    zh_nodes = [norm_ws(x) for x in NODE_RE.findall(zh_text)]
    if en_nodes != zh_nodes:
        errs.append(f"@node mismatch: expected {en_nodes}, got {zh_nodes}")

    en_menu = extract_menu_nodes(en_text)
    zh_menu = extract_menu_nodes(zh_text)
    if en_menu != zh_menu:
        errs.append(f"@menu targets mismatch: expected {en_menu}, got {zh_menu}")

    en_ops = Counter(norm_ws(x) for x in OPINDEX_RE.findall(en_text))
    zh_ops = Counter(norm_ws(x) for x in OPINDEX_RE.findall(zh_text))
    if en_ops != zh_ops:
        errs.append(f"@opindex mismatch: missing={dict(en_ops - zh_ops)} extra={dict(zh_ops - en_ops)}")

    en_fns = Counter(norm_ws(x) for x in FINDEX_RE.findall(en_text))
    zh_fns = Counter(norm_ws(x) for x in FINDEX_RE.findall(zh_text))
    if en_fns != zh_fns:
        errs.append(f"@findex mismatch: missing={dict(en_fns - zh_fns)} extra={dict(zh_fns - en_fns)}")

    en_defs = Counter((m[0], norm_ws(m[1])) for m in DEF_RE.findall(en_text))
    zh_defs = Counter((m[0], norm_ws(m[1])) for m in DEF_RE.findall(zh_text))
    if en_defs != zh_defs:
        errs.append(f"@def* signatures mismatch: missing={list((en_defs - zh_defs).items())[:5]} extra={list((zh_defs - en_defs).items())[:5]}")

    en_xrefs = Counter(norm_ws(x) for x in XREF_RE.findall(en_text))
    zh_xrefs = Counter(norm_ws(x) for x in XREF_RE.findall(zh_text))
    if en_xrefs != zh_xrefs:
        errs.append(f"@xref/@pxref/@ref targets mismatch: missing={dict(en_xrefs - zh_xrefs)} extra={dict(zh_xrefs - en_xrefs)}")

    errs.extend(check_makeinfo(zh, zh_text))
    return errs


def check_man(rel: str) -> list[str]:
    errs: list[str] = []
    zh = ROOT / rel
    if not zh.exists():
        return [f"missing Chinese man page {rel}"]
    try:
        zh_text = zh.read_text(encoding="utf-8")
    except UnicodeDecodeError as e:
        return [f"not valid UTF-8: {e}"]
    cjk_count = len(CJK_RE.findall(zh_text))
    if cjk_count < 30:
        errs.append(f"too few Chinese characters ({cjk_count} < 30)")
    groff = shutil.which("groff")
    if groff is not None:
        p = subprocess.run([groff, "-K", "utf8", "-man", "-Tutf8", "-ww", "-W", "break", "-z", str(zh)],
                           capture_output=True, text=True, timeout=60)
        log = ((p.stdout or "") + "\n" + (p.stderr or "")).strip()
        if p.returncode != 0 or log:
            errs.append(f"groff warnings/error (rc={p.returncode}): {log[:400]}")
    return errs


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--allow-master", action="store_true")
    ap.add_argument("files", nargs="+")
    args = ap.parse_args()

    failures: dict[str, list[str]] = {}
    if not args.allow_master and (ROOT / "doc" / "zh_CN" / "c23.texi").exists():
        failures["doc/zh_CN/c23.texi"] = [
            "doc/zh_CN/c23.texi must NOT be created yet (Pages publishes as soon as it exists)"
        ]
    for rel in args.files:
        if rel.endswith(".texi"):
            e = check_texi(rel)
        elif rel.endswith(".1"):
            e = check_man(rel)
        else:
            e = [f"unsupported file type: {rel}"]
        if e:
            failures[rel] = e
    out = {"tool": "check_zh_doc", "checked": len(args.files), "failures": failures, "ok": not failures}
    print(json.dumps(out, ensure_ascii=False, indent=1))
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
