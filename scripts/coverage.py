#!/usr/bin/env python3
"""Coverage report (language features, preprocessor features, libc symbols per header). LOCKED.

  coverage.py --results build/e2e-all.json [--label "W3"] [--history]
A feature/symbol is:
  passing   ≥1 test lists it in FEATURES and all such tests pass
  partial   some but not all of its tests pass
  failing   it has tests, none pass
  untested  no test lists it
libc symbols additionally record `declared` (name appears in include/<header>) and `defined`
(functions: global symbol in build/sysroot/lib/libc.a).
Writes reports/coverage.json, reports/coverage.md; with --history appends a line to
reports/coverage_history.jsonl.
"""
from __future__ import annotations

import argparse
import json
import re
import struct
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import ROOT, write_json  # noqa: E402


def ar_defined_symbols(path: Path) -> set:
    """Global defined symbols of all ELF64 members of an ar archive (minimal parser)."""
    out = set()
    if not path.exists():
        return out
    b = path.read_bytes()
    if b[:8] != b"!<arch>\n":
        return out
    off = 8
    while off + 60 <= len(b):
        size = int(b[off + 48:off + 58].decode().strip() or 0)
        data = b[off + 60:off + 60 + size]
        off = off + 60 + size + (size & 1)
        if data[:4] != b"\x7fELF":
            continue
        try:
            shoff = struct.unpack_from("<Q", data, 40)[0]
            shentsize, shnum = struct.unpack_from("<HH", data, 58)
            secs = [struct.unpack_from("<IIQQQQIIQQ", data, shoff + i * shentsize) for i in range(shnum)]
            for s in secs:
                if s[1] != 2:   # SHT_SYMTAB
                    continue
                strtab = secs[s[6]]
                for k in range(s[5] // 24):
                    name, info, _o, shndx, _v, _sz = struct.unpack_from("<IBBHQQ", data, s[4] + k * 24)
                    if shndx != 0 and (info >> 4) in (1, 2):
                        n0 = strtab[4] + name
                        n1 = data.index(b"\0", n0)
                        out.add(data[n0:n1].decode(errors="replace"))
        except Exception:
            continue
    return out


def classify(tests: list, status: dict) -> str:
    if not tests:
        return "untested"
    ok = sum(1 for t in tests if status.get(t) == "pass")
    if ok == len(tests):
        return "passing"
    return "partial" if ok else "failing"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--results", required=True)
    ap.add_argument("--label", default="")
    ap.add_argument("--history", action="store_true")
    a = ap.parse_args()
    res = json.loads(Path(a.results).read_text())["results"]
    status = {r["id"]: r["status"] for r in res}
    by_feature = {}
    for r in res:
        for f in r.get("features", []):
            by_feature.setdefault(f, []).append(r["id"])
    report = {"label": a.label, "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
              "tests": {"total": len(res), "passed": sum(1 for r in res if r["status"] == "pass")}}
    for cat in ("lang", "pp"):
        feats = json.loads((ROOT / "spec" / "catalog" / (cat + ".json")).read_text())["features"]
        areas = {}
        for f in feats:
            c = classify(by_feature.get(f["id"], []), status)
            ar = areas.setdefault(f["area"], {"total": 0, "passing": 0, "partial": 0, "failing": 0, "untested": 0})
            ar["total"] += 1
            ar[c] += 1
        tot = {k: sum(v[k] for v in areas.values()) for k in ("total", "passing", "partial", "failing", "untested")}
        report[cat] = {"areas": areas, "total": tot, "percent_passing": round(100.0 * tot["passing"] / max(1, tot["total"]), 1)}
    lib = json.loads((ROOT / "spec" / "catalog" / "libc.json").read_text())
    defined = ar_defined_symbols(ROOT / "build" / "sysroot" / "lib" / "libc.a")
    headers = {}
    for f in lib["features"]:
        h = headers.setdefault(f["header"], {"total": 0, "passing": 0, "partial": 0, "failing": 0, "untested": 0, "declared": 0, "defined": 0})
        hdr = ROOT / "include" / f["header"]
        text = hdr.read_text(errors="replace") if hdr.exists() else ""
        word = f["symbol"].split()[-1]
        if re.search(r"\b%s\b" % re.escape(word), text):
            h["declared"] += 1
        if f["kind"] == "function" and word in defined:
            h["defined"] += 1
        h["total"] += 1
        h[classify(by_feature.get(f["id"], []), status)] += 1
    for h in headers.values():
        h["percent_passing"] = round(100.0 * h["passing"] / max(1, h["total"]), 1)
    tot = {k: sum(v[k] for v in headers.values()) for k in ("total", "passing", "partial", "failing", "untested", "declared", "defined")}
    report["libc"] = {"headers": headers, "total": tot, "percent_passing": round(100.0 * tot["passing"] / max(1, tot["total"]), 1),
                      "optional_not_provided": lib.get("optional_not_provided", {})}
    write_json(ROOT / "reports" / "coverage.json", report)
    md = ["# Coverage %s (%s)" % (a.label, report["timestamp_utc"]), "",
          "Tests: %d/%d passing" % (report["tests"]["passed"], report["tests"]["total"]), ""]
    for cat in ("lang", "pp"):
        md += ["## %s — %.1f%% of features passing" % (cat, report[cat]["percent_passing"]), "",
               "| area | features | passing | partial | failing | untested |", "|---|---|---|---|---|---|"]
        for ar, v in sorted(report[cat]["areas"].items()):
            md.append("| %s | %d | %d | %d | %d | %d |" % (ar, v["total"], v["passing"], v["partial"], v["failing"], v["untested"]))
        md.append("")
    md += ["## libc — %.1f%% of symbols passing" % report["libc"]["percent_passing"], "",
           "| header | symbols | declared | defined(fn) | passing | partial | failing | untested |", "|---|---|---|---|---|---|---|---|"]
    for h, v in sorted(headers.items()):
        md.append("| %s | %d | %d | %d | %d | %d | %d | %d |" % (h, v["total"], v["declared"], v["defined"], v["passing"], v["partial"], v["failing"], v["untested"]))
    (ROOT / "reports" / "coverage.md").write_text("\n".join(md) + "\n")
    if a.history:
        with open(ROOT / "reports" / "coverage_history.jsonl", "a") as fh:
            fh.write(json.dumps({"label": a.label, "t": report["timestamp_utc"], "tests": report["tests"],
                                 "lang": report["lang"]["percent_passing"], "pp": report["pp"]["percent_passing"],
                                 "libc": report["libc"]["percent_passing"]}) + "\n")
    print("\n".join(md[:4]))
    print(json.dumps({"lang": report["lang"]["percent_passing"], "pp": report["pp"]["percent_passing"], "libc": report["libc"]["percent_passing"]}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
