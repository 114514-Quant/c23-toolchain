# lean-c23 — design (LOCKED, Leader-owned)

A self-contained C23 (ISO/IEC 9899:2024) toolchain for x86_64 Linux written in Lean 4.15:
compiler, assembler, linker, C library and headers. The only runtime dependency of a produced
program is the Linux kernel system-call interface.

## 1. Pipeline

```
file.c ──Lex.ppTokenize──▶ PPToken[] ──PP.preprocess──▶ PPToken[] ──Lex.convertTokens──▶ Token[]
   ──Parse.parseTranslationUnit──▶ AST ──Sema.analyze──▶ TAST ──IR.lowerTU──▶ IR.Module
   ──IR.verifyModule (every compile)──▶ ──Opt.optimize──▶ ──CG.codegen──▶ X86.AsmProgram
   ──Asm.assemble──▶ Obj.ObjFile ──Elf.writeRel──▶ file.o
file.s ──Asm.parseAsm──▶ X86.AsmProgram ──Asm.assemble──▶ Obj.ObjFile
*.o + libc.a + crt1.o ──Elf.readRel / Link.readArchive──▶ Link.linkAll ──▶ Obj.ExecImage ──Elf.writeExec──▶ a.out
```

Every arrow is a pure Lean function with a fixed signature declared in a module owned by one task.
The data types between stages live in `C23/Core/*.lean` (LOCKED). Mutually recursive stages that are
split over several files (parser, Sema, lowering) communicate through *hooks* records
(`Parse.Hooks`, `Sema.SemaHooks`, `IR.LowerHooks`) tied together in the LOCKED `*/Main.lean` files
with a lazily evaluated fuel counter.

The compiler never starts another process (`IO.Process` is rejected by `scripts/audit_lean.py`).
Lean itself compiles `c23cc` with the C compiler bundled in the Lean toolchain; that is part of
Lean, not a system dependency.

## 2. Target decisions (System V AMD64 ABI, LP64)

| item | decision |
|---|---|
| `char` | signed, 8 bits |
| `short/int/long/long long` | 2 / 4 / 8 / 8 bytes |
| pointers, `size_t`, `ptrdiff_t`, `intmax_t` | 8 bytes; `size_t` = `unsigned long`, `ptrdiff_t` = `intmax_t` = `long` |
| `wchar_t` | `int` (UTF-32); `char16_t` = `unsigned short`, `char32_t` = `unsigned int`, `char8_t` = `unsigned char` |
| `bool` | 1 byte, width 1 |
| `float`, `double` | IEEE binary32 / binary64 (SSE2) |
| `long double` | x87 80-bit extended, size 16, align 16 |
| `_BitInt(N)` | `BITINT_MAXWIDTH` = 65535; N ≤ 64: smallest of 1/2/4/8 bytes (alignment = size); N > 64: `ceil(N/64)` little-endian 8-byte limbs, alignment 8 |
| `_Decimal32/64/128` | IEEE 754-2008 decimal, BID encoding as GCC x86-64 (libgcc); size = alignment = 4/8/16; `DEC_EVAL_METHOD` 0; library in `libc/src/dfp` (`%H/%D/%DD`, `strtodN`, `<math.h>` dN functions, `fe_dec_getround/setround`) |
| `max_align_t` | alignment 16 |
| `__builtin_va_list` | `struct __va_list_tag[1]` (gp_offset, fp_offset, overflow_arg_area, reg_save_area) |
| multibyte encoding | UTF-8 in the only supported locale `"C"` |
| executables | static, non-PIE ELF64 `ET_EXEC`, first segment at 0x401000, entry `_start`; `-shared -fPIC` links an ELF shared object (`ET_DYN`) |
| threads | C11 `<threads.h>` and POSIX threads; `thread_local` = ELF TLS (`PT_TLS`, local-exec model) |
| optional features | all provided: `__STDC_NO_ATOMICS__`, `__STDC_NO_COMPLEX__`, `__STDC_NO_THREADS__` not defined; `__STDC_IEC_60559_DFP__` and `__STDC_IEC_60559_BFP__` = `202311L` in the C23 dialects; `__STDC_IEC_559__` = `1` (Annex F for float/double; long double is a non-IEC 60559 extension, `LDBL_IS_IEC_60559` = 0) |
| VLAs | supported (`__STDC_NO_VLA__` not defined) |

Predefined macros: see `C23/PP/Types.lean` (`__STDC_VERSION__` = `202311L`, `__x86_64__`, `__linux__`,
`__LP64__`, `__c23cc__`, ...).

## 3. Compiler builtins (GCC-compatible spellings)

`__builtin_va_list`, `__builtin_va_start(ap[, last])`, `__builtin_va_arg(ap, T)`, `__builtin_va_end(ap)`,
`__builtin_va_copy(d, s)`, `__builtin_offsetof(T, member-designator)`, `__builtin_alloca(n)`,
`__builtin_add_overflow(a, b, res)`, `__builtin_sub_overflow`, `__builtin_mul_overflow` (exact
mathematical result, any integer types — used by `<stdckdint.h>`), `__builtin_expect(e, c)`,
`__builtin_unreachable()`, `__builtin_trap()`, `__builtin_bswap16/32/64`, `__builtin_clz/ctz/popcount`
(+ `l`, `ll` suffixes), `__builtin_inf()`, `__builtin_inff()`, `__builtin_infl()`, `__builtin_nan("")`,
`__builtin_nanf("")`, `__builtin_nanl("")`, `__builtin_huge_val()`, `__builtin_huge_valf()`,
`__builtin_huge_vall()`. No inline assembly (not standard C): libc uses `.s` files.

Headers must work both with `c23cc` and with Lean's bundled clang 15 (used for the host-mode libc
build): use only these builtins; write `va_start` as
`#define va_start(ap, ...) __builtin_va_start(ap __VA_OPT__(,) __VA_ARGS__)`. clang 15 lacks some C23
features (`typeof`, `nullptr`, `constexpr`, `auto` inference, `#embed`, `enum E : T`): guard such
constructs in headers with `#if defined(__c23cc__) || !defined(__clang__) || __clang_major__ >= 16`
(e.g. `typedef typeof(nullptr) nullptr_t;`).

## 4. The C library

* Headers: `include/*.h` — the *specification* of the library (Wave 1), locked afterwards.
  Every header has an include guard, uses only C23 + the builtins above, and declares exactly the
  C23 interface (Annex B). `FILE` is `typedef struct _c23_FILE FILE;` (opaque).
* Sources: `libc/src/<area>/*.c` compiled by `c23cc` (final build) or by Lean's clang (host-mode
  reference build used while the compiler is incomplete). Assembly: `libc/arch/x86_64/*.s`
  (`crt1.s` = `_start`; `syscall.s` = `__syscall0..6`; `setjmp.s`; signal restorer).
* Internal contracts (LOCKED): `libc/src/internal/syscall.h`, `libc/src/internal/stdio_impl.h`.
* `scripts/build_libc.py --cc c23cc|host` builds `build/sysroot` or `build/hostroot`
  (`include/`, `lib/crt1.o`, `lib/libc.a`).

## 5. Driver (`c23cc`)

GCC-compatible subset: `-E -S -c -fsyntax-only -o F -I D -isystem D -D N[=V] -U N -L D -lNAME
-nostdinc -nostdlib -nostartfiles -static -O0 -O1 -O2 -g -w -Wall -Werror -std=c23|c2x|gnu23
--sysroot=D --emit-ir -v --version`. Inputs `.c .s .o .a`. Diagnostics `file:line:col: error: msg`,
exit status 1 on error. Sysroot: `--sysroot`, else `$C23_SYSROOT`, else `<repo>/build/sysroot`.
Tools: `c23ar` (archives), `c23-unit` (unit tests), `c23-objdump` (disassembler).

## 6. Verification strategy

1. **Locked contracts**: Core types, hook records, pipeline signatures, test framework, scripts,
   catalogs and (after Gate 1) all tests and headers are hash-locked (`specs.lock.json`).
2. **Proof obligations** (`C23/Spec/Obligations.lean`, statements written by the Leader; tasks
   only write proofs in `C23/Proofs/*.lean`): UTF-8/16 round trips, integer promotions and usual
   arithmetic conversions, the System V layout core, integer conversion wrap, `#if` arithmetic,
   constant folding and algebraic rewrites against the `BitVec` reference semantics
   (`C23/Spec/IRSem.lean`), IR verifier and CFG-cleanup invariants, little-endian codecs.
3. **Translation validation at every compile**: `IR.verifyModule`; register-allocation checker;
   encoder/decoder agreement (cross-validation wave).
4. **Tests**: unit vectors (`Tests/Unit`, `lake exe c23-unit`), end-to-end C tests
   (`tests/c/**`, `scripts/run_tests.py`) whose expected outputs are validated against gcc+glibc
   or clang (`scripts/validate_tests.py`), x86 encodings validated against GNU as.
5. **Coverage** (`scripts/coverage.py`): language features (`spec/catalog/lang.json`),
   preprocessor features (`pp.json`), per-header library symbols (`libc.json`), recorded per wave
   in `reports/coverage_history.jsonl`.
6. **Self-containment** (`scripts/check_selfcontained.py`): compile + link with an empty `PATH`,
   static ELF without `PT_INTERP`/`PT_DYNAMIC`, no process spawning in the compiler.

## 7. Test file format

See the header of `scripts/run_tests.py`. Summary:

```c
// FEATURES: lang.expr.shift lang.type.promotion     (ids from spec/catalog/*.json; required)
// MODE: run | compile | compile-fail | pp            (default run; compile/compile-fail use -fsyntax-only)
// EXIT: 0                                            (expected exit status)
// FILES: aux/helper.c aux/start.s                    (extra sources; put them in an aux/ subdirectory)
// ORACLE: any | gcc | clang | none                   (who can validate the expected output)
```
`<name>.expected` = exact expected stdout (create it even if empty). `MODE: pp` compares
`c23cc -E` output token-wise with `<name>.i`. Tests outside `tests/c/libc/` may use only the library
subset of `tests/oracle_rt/README.md` and no floating printf conversions. Library tests should be
self-checking (return a nonzero exit status identifying the failed check) so they do not depend on
`printf` unless they test it.
