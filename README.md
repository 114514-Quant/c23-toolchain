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

## Documentation and downloads

- **English** · [User manual](https://114514-quant.github.io/c23-toolchain/) · [Getting started](https://114514-quant.github.io/c23-toolchain/Getting-Started.html)
- **简体中文** · [用户手册](https://114514-quant.github.io/c23-toolchain/zh_CN/) · [快速入门](https://114514-quant.github.io/c23-toolchain/zh_CN/Getting-Started.html)
- **Linux x86-64** · [Download the latest prerelease](https://github.com/114514-Quant/c23-toolchain/releases) with `c23cc`, `c23ar`, `c23-objdump`, headers and the C library built by `c23cc`.

This public repository contains a single sanitized snapshot. Each update replaces the previous commit. Only the latest prerelease is kept.
