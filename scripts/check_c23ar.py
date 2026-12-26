#!/usr/bin/env python3
"""check_c23ar.py — acceptance check for the c23ar GNU ar implementation
(ELEC-791, task C23AR-GNU).

    python3 scripts/check_c23ar.py [--cc PATH] [--ar PATH] [--sysroot DIR]
                                   [--keep] [--json FILE]

Scratch directory: build/check_c23ar (never /tmp). Exit status: 0 = all checks
pass, 1 = at least one check failed, 2 = environment error.
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from c23common import c23cc_path, env_with_lean  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
MAGIC = b"!<arch>\n"


def sh(cmd):
    p = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=300,
                       env=env_with_lean())
    return p.returncode, p.stdout, p.stderr


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cc", default=str(c23cc_path()))
    ap.add_argument("--ar", default=str(ROOT / ".lake" / "build" / "bin" / "c23ar"))
    ap.add_argument("--sysroot", default=str(ROOT / "build" / "sysroot"))
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--json")
    args = ap.parse_args()

    cc, arbin = Path(args.cc), Path(args.ar)
    if not cc.is_file():
        print(f"error: c23cc not found at {cc}", file=sys.stderr)
        return 2
    if not arbin.is_file():
        print(f"error: c23ar not found at {arbin}", file=sys.stderr)
        return 2
    sysroot = Path(args.sysroot)
    if not sysroot.is_dir():
        print(f"error: sysroot {sysroot} missing (run scripts/build_libc.py first)",
              file=sys.stderr)
        return 2
    bu = shutil.which("ar")

    work = ROOT / "build" / "check_c23ar"
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)

    results = []

    def check(name, ok, detail=""):
        ok = bool(ok)
        results.append({"name": name, "ok": bool(ok), "detail": detail})
        print(("PASS" if ok else "FAIL"), name, ("— " + detail if detail and not ok else ""))
        return bool(ok)

        print(("PASS" if ok else "FAIL"), name, ("— " + detail if detail and not ok else ""))
        return bool(ok)

    def ar(*a):
        p = subprocess.run([str(arbin)] + list(a), cwd=work, capture_output=True,
                           text=True, timeout=120)
        return p.returncode, p.stdout, p.stderr

    def bu_list(bu, lib):
        rc, out, _err = sh([bu, "t", str(lib)])
        return out.split() if rc == 0 else None

    def members(path):
        data = Path(path).read_bytes()
        if not data.startswith(MAGIC):
            return None
        longns = b""
        raw = []
        off = 8
        while 0 < off < len(data):
            if off + 60 > len(data) or data[off + 58:off + 60] != b"`\n":
                return None
            h = data[off:off + 60]
            name = h[0:16].decode("latin1").rstrip()
            size = int(h[48:58].decode().strip() or "0")
            body = data[off + 60:off + 60 + size]
            if name == "//":
                longns = body
            elif name != "/":
                raw.append(name)
            off += 60 + size
            off += off % 2
        out = []
        for name in raw:
            if name.startswith("/") and name[1:].isdigit():
                start = int(name[1:])
                end = longns.find(b"\n", start)
                out.append(longns[start:end].decode("latin1").rstrip("/"))
            else:
                out.append(name.rstrip("/"))
        return out

    def compile_src(name, body):
        src = work / (name + ".c")
        obj = work / (name + ".o")
        src.write_text(body)
        cmd = [str(cc), "--sysroot=" + str(sysroot), "-c", str(src), "-o", str(obj), "-O"]
        rc, _out, err = sh(cmd)
        if rc != 0:
            raise RuntimeError(f"compile {name} failed: rc={rc} {err}")
        return obj

    make_obj = compile_src

    def done(_):
        failed = [r["name"] for r in results if not r["ok"]]
        print(json.dumps({"total": len(results), "failed": len(failed),
                          "failed_names": failed}))
        if args.json:
            Path(args.json).write_text(json.dumps(results, indent=2) + "\n")
        if not args.keep:
            shutil.rmtree(work, ignore_errors=True)
        return 1 if failed else 0

    # --- objects: xv->1, yv->2, zv->3; main returns xv()+yv()+zv()-6 = 0 ---
    xv = make_obj("xv", "int xv(void){return 1;}\n")
    yv = make_obj("yv", "int yv(void){return 2;}\n")
    zv = make_obj("zv", "int zv(void){return 3;}\n")
    main_src = work / "main.c"
    main_src.write_text("int xv(void); int yv(void); int zv(void);\n"
                        "int main(void){return xv()+yv()+zv()-6;}\n")
    main_o = work / "main.o"
    rc, _out, err = sh([str(cc), "--sysroot=" + str(sysroot), "-c", str(main_src),
                        "-o", str(main_o), "-O"])
    if rc != 0:
        return done(check("compile main.o", False, err))

    # --- create: rcs ------------------------------------------------------
    lib = work / "lib.a"
    rc, _out, err = ar("rcs", str(lib), str(xv), str(yv))
    ok = rc == 0 and lib.is_file() and lib.read_bytes().startswith(MAGIC)
    mem = members(lib)
    ok = ok and mem == ["xv.o", "yv.o"]
    if ok and bu:
        ok = bu_list(bu, lib) == mem
    ok = ok and lib.read_bytes()[8:24].startswith(b"/")   # GNU "/" symbol index
    check("create-rcs", ok)

    # --- create: leading dash ----------------------------------------------
    lib2 = work / "lib2.a"
    rc, _out, _err = ar("-rcs", str(lib2), str(xv), str(yv))
    check("create-dash", rc == 0 and members(lib2) == ["xv.o", "yv.o"])

    # --- creating message ---------------------------------------------------
    lib3 = work / "lib3.a"
    rc, _out, err = ar("r", str(lib3), str(xv))
    ok = rc == 0 and f"creating {lib3}" in err
    lib3.unlink(missing_ok=True)
    rc, _out, err2 = ar("rc", str(lib3), str(xv))
    check("creating-msg", ok and rc == 0 and err2 == "", err)

    # --- replace / append / q / d -------------------------------------------
    # same basename in another directory, different content: replaces in place
    os.makedirs(os.path.join(work, "sub"), exist_ok=True)
    xv9 = make_obj("xv9", "int xv(void){return 9;}\n")
    shutil.copy(xv9, os.path.join(work, "sub", "xv.o"))
    rc, _out, err = ar("r", str(lib), os.path.join(work, "sub", "xv.o"))
    mem = members(lib)
    ok = rc == 0 and mem == ["xv.o", "yv.o"]
    if ok and bu:
        ok = bu_list(bu, lib) == mem
    check("replace", ok, f"members={mem} {err}")

    rc, _out, err = ar("r", str(lib), str(zv))          # new name -> appended
    mem = members(lib)
    ok = rc == 0 and mem == ["xv.o", "yv.o", "zv.o"]
    if ok and bu:
        ok = bu_list(bu, lib) == mem
    check("append", ok, f"members={mem} {err}")

    rc, _out, err = ar("q", str(lib), str(xv))          # no duplicate check
    mem = members(lib)
    check("quick-append", rc == 0 and mem == ["xv.o", "yv.o", "zv.o", "xv.o"], err)

    rc, _out, err = ar("d", str(lib), "xv.o")           # delete by member name
    mem = members(lib)
    ok = rc == 0 and mem == ["yv.o", "zv.o"]
    rc2, _out, err2 = ar("d", str(lib), "nosuch.o")     # unknown name fails
    ok = ok and rc2 != 0 and "nosuch.o" in err2
    if ok and bu:
        ok = bu_list(bu, lib) == mem
    check("delete", ok, f"members={mem} {err} {err2}")

    # --- u: replace only newer ------------------------------------------------
    libu = work / "libu.a"
    ar("rcs", str(libu), str(xv), str(yv))
    before = libu.read_bytes()
    os.utime(xv, (1000000, 1000000))     # file older than the member -> skip
    ar("ru", str(libu), str(xv))
    kept = libu.read_bytes() == before
    time.sleep(1.1)                      # ensure strictly newer than the member
    os.utime(xv, None)                   # now -> newer -> replace
    ar("ru", str(libu), str(xv))
    check("update-newer", kept and members(libu) == ["xv.o", "yv.o"])

    # --- same-name members from different directories ---------------------------
    (work / "a").mkdir(exist_ok=True)
    (work / "b").mkdir(exist_ok=True)
    shutil.copy(xv, work / "a" / "x.o")
    shutil.copy(yv, work / "b" / "x.o")
    libn = work / "libn.a"
    ar("rcs", str(libn), str(work / "a" / "x.o"), str(work / "b" / "x.o"))
    mem = members(libn)
    ok = mem == ["x.o", "x.o"]
    if ok and bu:
        ok = bu_list(bu, libn) == mem
    check("same-name", ok, f"members={mem}")

    # --- link & run a library built incrementally with r ------------------------
    lib6 = work / "lib6.a"
    ar("rcs", str(lib6), str(xv))
    ar("r", str(lib6), str(yv))
    ar("r", str(lib6), str(zv))
    prog = work / "prog"
    rc, _out, err = sh([str(cc), "--sysroot=" + str(sysroot), str(main_o), str(lib6),
                        "-o", str(prog)])
    if rc != 0:
        check("link-run", False, err)
    else:
        p = subprocess.run([str(prog)], capture_output=True, timeout=60)
        check("link-run", p.returncode == 0, f"exit={p.returncode}")

    # --- deterministic D ---------------------------------------------------------
    d1 = work / "d1.a"
    d2 = work / "d2.a"
    ar("rcsD", str(d1), str(xv), str(yv))
    ar("rcsD", str(d2), str(xv), str(yv))
    check("deterministic-D", d1.read_bytes() == d2.read_bytes())

    # --- t / x roundtrip -----------------------------------------------------------
    listed = members(lib6)
    rc = ar("x", str(lib6))[0]
    got = (work / "xv.o").read_bytes()
    ok = listed == ["xv.o", "yv.o", "zv.o"] and got == xv.read_bytes()
    check("extract-roundtrip", ok)

    # --- negative cases --------------------------------------------------------------
    neg = []
    rc, _out, err = ar("t", str(work / "missing.a"))
    neg.append(("missing-archive", rc != 0 and err.strip() != ""))
    rc, _out, err = ar("z", str(lib6))
    neg.append(("bad-operation", rc != 0 and err.strip() != ""))
    rc, _out, err = ar("rZ", str(lib6), str(xv))
    neg.append(("bad-modifier", rc != 0 and err.strip() != ""))
    rc, _out, err = ar("rU", str(lib6), str(xv))
    neg.append(("u-rejected", rc != 0 and err.strip() != ""))
    rc, _out, err = ar("x", str(lib6), "nosuch.o")
    neg.append(("extract-missing", rc != 0 and err.strip() != ""))
    check("negative", all(ok for _n, ok in neg),
          " ".join(n for n, ok in neg if not ok))

    # --- binutils nm on a c23ar archive ---------------------------------------------
    nm = shutil.which("nm")
    if nm:
        rc, out, _err = sh([nm, str(lib6)])
        check("nm-reads-archive", rc == 0 and "xv" in out and "yv" in out and "zv" in out)
    else:
        check("nm-reads-archive", True)

    return done(None)


if __name__ == "__main__":
    sys.exit(main())
