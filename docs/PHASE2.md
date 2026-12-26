# lean-c23 — phase 2 design (LOCKED, Leader-owned; ELEC-500)

Phase 2 turns the C23 core toolchain into one that compiles real C11/C17/C23 code: existing defects
fixed, C11/C17 dialects, diagnostics (several errors per run, warnings, `-W…`), POSIX subset,
threads and atomics, GNU extensions, DWARF line tables, a real optimisation pipeline, later PIC /
shared libraries / `_Complex` / wide `_BitInt`. This file is the contract every phase-2 task works
against; `docs/DESIGN.md` still holds for everything it does not change. Read the section of your
area, the header comment of every file you own, and your task's entry in `tasks_manifest.json`.

## 1. How the work is split

* One task = one set of owned files (`owned_files` globs, exclusive among live tasks). Tasks that
  need the same file run one after another (`blocked-by` on the issue). `submit_task.sh` copies your
  owned files wholesale onto the latest `main`, so never edit anything else.
* The Leader changed every locked file phase 2 needs before the tasks started (the *contract*,
  commit `[spec-lock] FIX-P2-MAN1`): new core types, hook/state fields, pipeline entry points,
  routing into new per-feature files that start as stubs, scripts, catalogs, headers. A stub file's
  header says which task owns it and what it must do.
* Locked files you think are wrong: do not edit them. Put the exact problem (file, line, evidence) in
  your issue and set it `blocked`; the Leader fixes contracts with a new `[spec-lock]` kit.

## 2. Dialects (`-std=`)

* `C23/Core/LangOpts.lean`: `LangOpts { std : CStd (c11|c17|c23), gnu, warn : WarnOpts, debug,
  optLevel, pic, pie, tls }`. The driver builds it (`Options.lang`; `optLevel` is copied in) and
  passes it to every stage: `PP.PPConfig.opts`, `Lex.ppTokenizeWith`, `Lex.convertTokensDiag`,
  `Parse.parseTranslationUnitDiags` (`PState.opts`), `Sema.analyzeDiags` (`SemaState.opts`),
  `IR.lowerTUWith` (`LState.opts`), `Opt.optimize`, `CG.codegenWith`.
* Spellings: `c11 c1x iso9899:2011` → (c11, strict); `gnu11 gnu1x`; `c17 c18 iso9899:2017/2018`;
  `gnu17 gnu18`; `c23 c2x iso9899:2024`; `gnu23 gnu2x`. **Default: gnu23** (C23 + GNU extensions,
  like GCC 15). Anything else (`c99`, `c89`, `-ansi`) is rejected.
* `__STDC_VERSION__` = 201112L / 201710L / 202311L (`PP.predefinedMacrosFor`). Strict modes predefine
  `__STRICT_ANSI__`; `-O1+` predefines `__OPTIMIZE__`, `-O0` `__NO_INLINE__`; `__ATOMIC_RELAXED` …
  `__ATOMIC_SEQ_CST` (0…5) are always predefined.
* Keywords (`Keyword.ofStringStd?`): before C23, `alignas alignof bool constexpr false nullptr
  static_assert thread_local true typeof typeof_unqual` are identifiers (`typeof` stays a keyword in
  gnu11/gnu17). `asm` is a keyword only in GNU dialects; `__asm__ __asm __inline__ __restrict__
  __volatile__ __const__ __signed__ __alignof__ __thread __complex__` always are. `__extension__` is
  dropped by the lexer. `__attribute__`, `__typeof__` stay identifiers handled by the parser.
* C11 semantics to implement: `int f();` declares a function without prototype
  (`AST.Derived.funcOld []` → `CType.func ret [] false (proto := false)`), calls use the default
  argument promotions, compatibility per C11 6.7.6.3p15; K&R definitions
  (`AST.ExternalDecl.funcDefKR`, `Derived.funcOld names`); `auto` is only a storage class; the C11
  header macros (`<stdbool.h>`, `<stdalign.h>`, `static_assert` in `<assert.h>`, `noreturn`,
  `thread_local` in `<threads.h>`) — the headers already switch on `__STDC_VERSION__`.
* C23-only constructs in c11/c17 mode follow GCC: diagnosed with `-pedantic` (warning) /
  `-pedantic-errors` (error), silently accepted as extensions otherwise — except where C11
  tokenisation or keywords make them invalid anyway (digit separators, `nullptr`, `constexpr`,
  `bool` as a type, …). The tests are validated against `gcc -std=c11|c17 -pedantic-errors`.

## 3. Diagnostics

* `Diag` has `flag : Option String` (warning option without `-W`) and `promoted`; rendering is GCC's
  `file:line:col: warning: msg [-Wflag]` / `[-Werror=flag]`.
* Create warnings ONLY through `WarnOpts.diag? flag loc msg` (Sema: `warnFlag flag loc msg`, parser:
  `warnAt`, PP: `cfg.opts.warn.diag?`) so `-w`, `-Wno-…`, `-Wall`, `-Wextra`, `-Werror`,
  `-Werror=…`, `-Wno-error=…` work uniformly. `C23.warnTable` lists every known flag and its group
  (on-by-default / `-Wall` / `-Wextra` / explicit / pedantic). Pedantic diagnostics use
  `pedWarn` / `pedanticAt` (flag `pedantic`).
* `permerrorFlags` (GCC 14 behaviour): `incompatible-pointer-types int-conversion
  implicit-function-declaration implicit-int return-mismatch declaration-missing-parameter-type`
  are errors by default, warnings with `-fpermissive` or `-Wno-error=<flag>`.
* Several errors per run: the parser records an error and resynchronises per external declaration
  and per block item (`Parse.recoverTo`, `PState.diags`); Sema runs every external declaration and
  every block item under `recover` (`SemaState.errors`). If the front end (PP/lexer/parser) reported
  an error, the driver prints all diagnostics and does not run Sema; otherwise it prints the front-end
  and Sema diagnostics together. `-Wfatal-errors` / `-fmax-errors=N` truncate (`WarnOpts.truncate`).
  The old single-error entry points (`Parse.parseTranslationUnit`, `Sema.analyze`) keep failing with
  the first error (unit tests use them).
* `#warning` is a `-Wcpp` warning collected in `PPState.diags` (`PP.preprocessDiags`).
* TAST-level warnings (unused, return-type, fallthrough, sign-compare, format, …) are computed after a
  successful analysis by `Sema.Lint.lintTU` and `Sema.LintFormat.lintFormats` (pure functions of the
  typed TU). `TStmt.marker .fallthrough` marks `[[fallthrough]];`. `LocalVar.maybeUnused`,
  `LocalVar.isRegister`, `TFunction.maybeUnused` carry the information the lint needs.

## 4. Contract routing map (stub files and owners)

| file | entry point | called from | owner task |
|---|---|---|---|
| `C23/Sema/GnuExpr.lean` | `checkStmtExpr`, `checkAlignofExpr` | `Sema.Expr` for `AST.Expr.stmtExpr` / `.alignofExpr` | PH2-GNU-EXPR |
| `C23/Sema/Atomic.lean` | `checkAtomicBuiltin` | `Sema.Expr` call of an undeclared `__atomic_*` / `__c11_atomic_*` / `__sync_*` | PH2-ATOMIC |
| `C23/Sema/Asm.lean` | `checkAsmStmt` | `Sema.Stmt` for `AST.Stmt.asm` | PH2-ASM-FE |
| `C23/Sema/Attr.lean` | `applyAttrs` (post-pass) | `Sema.analyzeDiags` | PH2-GNU-ATTR |
| `C23/Sema/Lint.lean` | `lintTU` | `Sema.analyzeDiags` | PH2-WARN-LINT |
| `C23/Sema/LintFormat.lean` | `lintFormats` | `Sema.analyzeDiags` | PH2-WARN-FORMAT |
| `C23/IR/LowerGnu.lean` | `lowerStmtExpr` | `IR.LowerExpr` | PH2-GNU-EXPR |
| `C23/IR/LowerAtomic.lean` | `tryAtomicRead/Assign/Update`, `lowerAtomicBuiltin` | `IR.LowerExpr`, `IR.Builtins` | PH2-ATOMIC |
| `C23/IR/LowerAsm.lean` | `lowerAsmStmt` | `IR.LowerStmt` | PH2-ASM-FE |
| `C23/CG/Atomic.lean` | `selectAtomic` | `CG.ISel` | PH2-ATOMIC |
| `C23/CG/InlineAsm.lean` | `selectInlineAsm` | `CG.ISel` | PH2-ASM-CG |
| `C23/Asm/Dwarf.lean` | `buildDebugSections` | `Asm.assemble` | PH2-DWARF-LINE |
| `C23/Opt/Pipeline.lean` | `runPipeline` | `Opt.optimize` | PH2-OPT-SSA |
| `C23/Opt/SSA.lean`, `GVN.lean`, `Loop.lean`, `Inline.lean` | `ssaOptimize`, `gvnOptimize`, `loopOptimize`, `inlineModule` | `Opt.runPipeline` | PH2-OPT-SSA / PH2-OPT-LOOP-GVN / PH2-OPT-INLINE |

Already implemented by the contract (owners of those files must keep them working): TLS addressing in
`IR.LowerExpr.lowerAddr` and `CG.ISel` (`tlsAddr`), `Marker` lowering, `__builtin_frame_address` /
`__builtin_return_address`, attribute fields copied through lowering and emitted by `CG.codegenWith`
(weak, section, alignment, aliases, `.init_array`/`.fini_array`, file-scope asm), `.file`/`.loc`
collection in `Asm.assemble`, IR verifier/interpreter/printer support of every new instruction,
`Instr.gprDefUse`/`mapParts` of every new x86 instruction.

## 5. Atomics

* `_Atomic` qualifier (`Quals.atomic`) and `_Atomic(T)` specifier: Sema keeps the qualifier;
  IR.LowerAtomic turns reads into `Inst.atomicLoad`, assignment into `Inst.atomicStore`, `+= -= &= |= ^=`
  and `++ --` on integers/pointers into `Inst.atomicRMW` (result computed from the returned old value),
  everything else (floating types, `*= /= …`) into a `cmpxchg` loop.
* Builtins → `TAST.Builtin.atomic*` (see C23/Core/TAST.lean for argument orders). `<stdatomic.h>`
  (task PH2-ATOMIC) implements the generic functions as macros over `__c11_atomic_*` or `__atomic_*`
  builtins and `_Generic`; `ATOMIC_*_LOCK_FREE` = 2 for sizes 1/2/4/8.
* x86 (CG.Atomic): load = `mov`; store / exchange = `xchg`; add/sub = `lock xadd`; other RMW and
  cmpxchg = `lock cmpxchg` (loop for RMW); fence = `mfence`. All sequentially consistent.
* `__STDC_NO_ATOMICS__` stays predefined until the integration task removes it.

## 6. Threads and TLS ABI

* Headers `<pthread.h>`, `<sched.h>`, `<semaphore.h>`, `<threads.h>` are LOCKED specifications with
  opaque object types (all-zero = default state). Internal contract: `libc/src/internal/thread.h`
  (TLS ABI, futex helpers in `futex.c`, `__c23_gettid`, `__c23_threads_started`) and
  `libc/src/internal/atomic.h` (`__a_cas`, `__a_swap`, `__a_fetch_add`, `__a_store`, `__a_barrier`,
  `__a_spin`; hand-encoded in `libc/arch/x86_64/atomic.s`, usable before compiler atomics exist).
* TLS ABI (x86-64 variant II, local-exec, static executables): `%fs` base = TP = address of the TCB,
  whose first word is TP; the PT_TLS block lies just below TP (start = TP − round_up(memsz, align));
  `sym@tpoff` = offset of `sym` in that block minus round_up(memsz, align) (negative).
* Compiler: a `TGlobal` with `isThreadLocal` becomes an `IR.Global` with `tls := true` and is addressed
  with `Inst.tlsAddr` (`mov %fs:0, t; lea sym@tpoff(t), d`), emitted into `.tdata`/`.tbss` — but only
  when `LangOpts.tls` is on. **Until the TLS tasks are integrated the default is off** (phase-1
  behaviour: thread-local objects are plain statics); tests of real TLS use
  `// CFLAGS: -ftls-model=local-exec`. The integration kit flips the default and removes
  `__STDC_NO_THREADS__`.
* Startup (PH2-PTHREAD-CORE): set up the main thread's TCB and TLS block from PT_TLS
  (AT_PHDR/AT_PHNUM) with `arch_prctl(ARCH_SET_FS)` before constructors and `main`; run
  `.init_array` entries (linker symbols `__init_array_start`/`__init_array_end`) and register the
  `.fini_array` runner with `atexit`.

## 7. Inline assembly (GNU)

`asm [volatile] ( "template" : outputs : inputs : clobbers )` → `AST.Stmt.asm` (parser, PH2-STD-PARSE)
→ `TStmt.asm` (Sema.Asm) → `Inst.asm AsmBlock` (IR.LowerAsm: register outputs get fresh vregs stored
back to the lvalues; memory operands pass addresses; immediates pass `Val.imm`) → CG.InlineAsm: pick
physical registers, substitute the template, parse it with `Asm.parseAsm`, emit input moves,
`Instr.asmUses`, the parsed instructions, `Instr.asmDefs` (outputs + clobbers), output moves. File-scope
`asm("…")` (`ExternalDecl.asm`) is parsed and appended by `CG.codegenWith`. The assembler must
understand every instruction used in real templates (task PH2-ASM-EXT).

## 8. Debug information (`-g`)

`-g` → `LangOpts.debug` → Sema emits `TStmt.marker (.srcLoc loc)` before each statement → lowering
emits `Inst.dbgLoc` → CG emits `Instr.dbgLoc 1 line col` (printed `.loc 1 line col`) and
`codegenWith` emits `.file 1 "<source>"` → `Asm.assemble` collects `LineRow`s and calls
`Asm.Dwarf.buildDebugSections` (PH2-DWARF-LINE) → non-allocated `.debug_*` sections with relocations
against `.text`. The linker (PH2-LINK-TLS) keeps them in the executable with relocations applied and
writes a section header table and `.symtab`, so `gdb` can set breakpoints by line, step and backtrace.
`-g` must never change program behaviour (gate: `ratchet_flags ["-g"]`).

## 9. Attributes

GNU `__attribute__((…))` and C23 `[[…]]` attributes reach the AST as `AST.Attr` (GNU ones with
`ns := some "gnu"`; PH2-STD-PARSE). `Sema.Attr.applyAttrs` (post-pass) maps them onto `TFunction` /
`TGlobal` / `LocalVar` fields and `TUnit.weakRefs/formats/aliases`; lowering copies them to IR and
`CG.codegenWith` emits them. `packed` / `aligned` on struct types need Sema.Decl (later task).

## 10. Optimisation

`Opt.runPipeline` (C23/Opt/Pipeline.lean): `-O1` = fold → CFG → SSA → fold; `-O2` = inline (module)
→ fold → CFG → SSA → GVN → loop → SSA → CFG → fold. Every pass result is kept only if `IR.verifyFunc`
/ `IR.verifyModule` accepts it. Atomic, asm, call, store and `dbgLoc` instructions must never be
removed or reordered across each other. Gates: the whole ratchet must still pass at `-O1` and `-O2`
(`ratchet_flags`). The libc is built with `-O1`.

## 11. Tests and verification

* New metadata keys (`scripts/run_tests.py`): `CFLAGS:` (extra c23cc flags; a `-std=` also replaces
  the oracle's `-std=c2x`), `DIAG: <regex>` (must match the compiler's stderr; repeatable),
  `NODIAG: <regex>` (must not match). `run_tests.py --extra-cflags "-O2"` runs a suite with extra flags.
* Put new tests in a directory your task owns: language tests under `tests/c/p2/<area>/`, library
  tests under `tests/c/libc/p2_<area>/` (only library tests may include POSIX/thread headers).
  Every new test needs `.expected` (run mode) and catalog `FEATURES` ids (`spec/catalog/*.json` have the
  phase-2 ids, `"phase": 2`). Expected outputs must be what GCC/glibc produce: on the worker only
  clang 15 is available as an oracle (`validate_tests.py`), so write portable tests; the Leader
  re-validates every new test with gcc 13 before accepting the task.
* New `verify_task.py` checks: `ratchet_flags` (ratchet with extra flags), `cmds` (commands that must
  exit 0, e.g. a task's own checker script under `scripts/p2/`), `texinfo` (`makeinfo` on the
  manual and on owned new chapters), `e2e` entries with `cflags`.
* The ratchet only grows: after each stage the Leader adds every new passing test to
  `reports/ratchet.json` with a `[spec-lock]` kit.

## 12. Documentation

Update the manual chapter(s) your task owns (listed in your task). New chapters are new files under
`doc/`; the integration task adds them to `doc/c23.texi`, updates Standards, Known Limitations and the
Library Status Summary from the task reports. Write facts from the code and tests, cite files.
