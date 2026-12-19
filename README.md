# lean-c23

A self-contained C23 toolchain for x86_64 Linux written in Lean 4: `c23cc` (preprocessor, compiler,
assembler, linker), `c23ar`, a C library and the standard headers. Programs it produces depend only
on Linux system calls.

* Design and decisions: `docs/DESIGN.md`
* User manual: `doc/c23.texi` (Texinfo; `makeinfo doc/c23.texi`, `makeinfo --html doc/c23.texi`); man pages `doc/c23cc.1`, `doc/c23ar.1`
* Lean 4 notes: `LEAN4_CHEATSHEET.md`
* Task contracts: `tasks_manifest.json`
* Build: `lake build`; unit tests: `./.lake/build/bin/c23-unit`; end-to-end: `python3 scripts/run_tests.py`
* Quick start: the "Getting Started" chapter of the manual (`doc/quickstart.texi`) walks through
  building the toolchain, compiling and running a first program, warnings, optimization,
  debugging and static libraries, with runnable examples in `doc/examples/quickstart/`
* Coverage: `python3 scripts/run_tests.py --json-out build/all.json && python3 scripts/coverage.py --results build/all.json`

---
This repository is a sanitized snapshot export with no history; each update replaces the single commit.
User manual (GCC-style Texinfo, built from `doc/c23.texi`): https://114514-quant.github.io/c23-toolchain/
Getting started (build, first program, warnings, optimization, debugging, static libraries): https://114514-quant.github.io/c23-toolchain/Getting-Started.html
Prebuilt x86_64 Linux binaries (c23cc, c23ar, c23-objdump, headers and the C library built by c23cc) are
published as a GitHub prerelease after every update; only the newest build is kept: https://github.com/114514-Quant/c23-toolchain/releases
