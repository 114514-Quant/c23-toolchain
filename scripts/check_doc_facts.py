#!/usr/bin/env python3
"""Check facts stated in the manuals against the built compiler (the "docfacts" gate).

Usage:
  python3 scripts/check_doc_facts.py                 # every fact, every documented file
  python3 scripts/check_doc_facts.py --task TASK     # only doc entries in files owned by TASK
  python3 scripts/check_doc_facts.py --list          # list fact ids

Facts live in tests/docfacts/*.json; each file holds a JSON list of objects:

  {"id": "bitint-maxwidth",
   "probe": {"src": "<C source>", "cflags": ["-std=c17"], "run": true, "stderr": false,
             "expect_fail": false},
   "expect": "<Python regex; the whole stripped probe output must match>",
   "docs": [{"files": ["doc/*.texi", "doc/zh_CN/*.texi"],
             "require": ["<regex that must occur in every listed file>"],
             "forbid": ["<regex that must not occur in any listed file>"]}]}

The probe is compiled with .lake/build/bin/c23cc --sysroot=build/sysroot.  With "run" the program
is executed and its stdout (plus stderr with "stderr") is the output; otherwise the compiler's
diagnostics are the output.  "expect_fail" requires the compilation to fail.  A fact without a
probe only checks the documents.

Document text is normalized before matching: Texinfo inline commands such as @code{X}, @samp{X},
@var{X}, @option{X} are replaced by their argument, @tab/@item/@itemx by a space, @minus{} by
"-", and all whitespace runs by one space.  "files" entries are glob patterns relative to the
repository root; with --task only files matching the task's owned_files are checked, and a
"require" pattern applies only to files that exist.

The last line of output is a JSON summary; the exit status is 0 iff every check passed.
"""
import argparse, fnmatch, glob, json, os, re, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CC = ROOT / ".lake/build/bin/c23cc"
SYSROOT = ROOT / "build/sysroot"


def normalize(text):
    text = re.sub(r"@c(omment)?\b[^\n]*", " ", text)
    text = text.replace("@minus{}", "-").replace("@dots{}", "...").replace("@leq{}", "<=").replace("@geq{}", ">=")
    prev = None
    while prev != text:
        prev = text
        text = re.sub(r"@[A-Za-z]+\{([^{}]*)\}", r"\1", text)
    text = re.sub(r"@(tab|item|itemx|headitem)\b", " ", text)
    text = text.replace("@@", "@").replace("@{", "{").replace("@}", "}")
    return re.sub(r"\s+", " ", text)


def owned_matcher(task):
    if task is None:
        return lambda f: True
    man = json.loads((ROOT / "tasks_manifest.json").read_text())
    if task not in man:
        sys.exit("unknown task %s" % task)
    globs = man[task].get("owned_files", [])

    def ok(f):
        return any(fnmatch.fnmatch(f, g) or f == g or (g.endswith("/**") and f.startswith(g[:-2])) for g in globs)
    return ok


def run_probe(probe, tmp):
    src = Path(tmp) / "probe.c"
    exe = Path(tmp) / "probe"
    src.write_text(probe.get("src", "int main(void){return 0;}\n"))
    if exe.exists():
        exe.unlink()
    cmd = [str(CC), "--sysroot=" + str(SYSROOT)] + list(probe.get("cflags", [])) + [str(src), "-o", str(exe)]
    c = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
    if probe.get("expect_fail"):
        return (c.returncode != 0), (c.stdout + c.stderr)
    if c.returncode != 0:
        return False, "compile failed: " + (c.stdout + c.stderr)[-800:]
    if not probe.get("run", True):
        return True, c.stdout + c.stderr
    r = subprocess.run([str(exe)], capture_output=True, text=True, timeout=60)
    out = r.stdout + (r.stderr if probe.get("stderr") else "")
    return True, out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--task")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    facts = []
    for f in sorted(glob.glob(str(ROOT / "tests/docfacts/*.json"))):
        for x in json.loads(Path(f).read_text()):
            x["_src"] = os.path.relpath(f, ROOT)
            facts.append(x)
    if a.list:
        for x in facts:
            print(x["id"], x["_src"])
        return 0
    ids = [x["id"] for x in facts]
    dup = sorted({i for i in ids if ids.count(i) > 1})
    if dup:
        print("duplicate fact ids: %s" % dup)
        print(json.dumps({"ok": False, "duplicates": dup}))
        return 1
    inscope = owned_matcher(a.task)
    cache = {}
    failures, checked = [], 0
    with tempfile.TemporaryDirectory(dir=str(ROOT / "build") if (ROOT / "build").is_dir() else None) as tmp:
        for x in facts:
            entries = []
            for d in x.get("docs", []):
                files = sorted({os.path.relpath(p, ROOT) for g in d.get("files", []) for p in glob.glob(str(ROOT / g))})
                files = [f for f in files if inscope(f)]
                if files:
                    entries.append((d, files))
            if a.task is not None and not entries:
                continue
            if "probe" in x:
                ok, out = run_probe(x["probe"], tmp)
                checked += 1
                if not ok or not re.fullmatch(x.get("expect", ".*"), out.strip(), re.S):
                    failures.append({"fact": x["id"], "kind": "probe", "output": out.strip()[-400:], "expect": x.get("expect")})
                    print("FAIL %s: probe output %r does not match %r" % (x["id"], out.strip()[-200:], x.get("expect")))
            for d, files in entries:
                for f in files:
                    if f not in cache:
                        cache[f] = normalize((ROOT / f).read_text(errors="replace"))
                    t = cache[f]
                    for rx in d.get("require", []):
                        checked += 1
                        if not re.search(rx, t):
                            failures.append({"fact": x["id"], "kind": "require", "file": f, "regex": rx})
                            print("FAIL %s: %s lacks /%s/" % (x["id"], f, rx))
                    for rx in d.get("forbid", []):
                        checked += 1
                        m = re.search(rx, t)
                        if m:
                            ctx = t[max(0, m.start() - 60):m.end() + 60]
                            failures.append({"fact": x["id"], "kind": "forbid", "file": f, "regex": rx, "context": ctx})
                            print("FAIL %s: %s still says /%s/: ...%s..." % (x["id"], f, rx, ctx))
    print(json.dumps({"ok": not failures, "task": a.task, "facts": len(facts), "checks": checked,
                      "failures": len(failures)}))
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
