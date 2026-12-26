# Cross-Review Report: Semantic Analysis (PH2-REV-SEMA)

Task: ELEC-544 / PH2-REV-SEMA — cross-review of the semantic-analysis work of
PH2-SEMA-DECL-P0 (ELEC-508, commit `b0543db`), PH2-SEMA-EXPR-P0 (ELEC-509) and
PH2-STD-SEMA (ELEC-537, commit `7286e5a`), all merged to main (`ca227dd`).

Scope of this review: the semantic-analysis (Sema) changes introduced by those
three tasks — constraint diagnostics (completeness and false positives),
unprototyped functions and K&R definitions, composite function types, VLA
semantics, and integer/ordinary constant expressions. Expected behavior is
anchored to GCC/glibc behavior as required by the task; see "Oracle caveat"
below for what was actually available on this machine.

## Method

- Read the three prerequisite diffs (`git show b0543db`, the EXPR-P0 NaN-bit
  fix, `git show 7286e5a`) and the surrounding Sema code (Sema/Decl.lean,
  Sema/Stmt.lean, Sema/Expr.lean).
- For each candidate defect, built a minimal repro and ran it through both the
  toolchain (`./.lake/build/bin/c23cc`) and the oracle compiler, keeping only
  defects where the oracle behavior is unambiguous.
- Encoded every confirmed defect as a minimal test under
  `tests/c/p2/review/sema/` (r01–r18). Tests that pass document behavior that
  was suspected to be broken but is actually correct (regression guards);
  tests that fail on the toolchain document the defects. All 18 tests agree
  with the oracle (`validate_tests.py`: 18/18 ok).

## Confirmed defects (each with a failing test)

### D1 — K&R definition: `float` parameter not converted back from double (r01)

`int f(x) float x; { return x == 1.5f; }` called as `f(1.5f)` returns the wrong
result: the callee sees 0.0 instead of 1.5. Under C11 6.9.1p10 / 6.5.2.2p6 the
parameter of an unprototyped function is subject to the default argument
promotions, so the *function type* takes `double` — but the *object* declared
in the K&R list has type `float`, and the callee must convert the incoming
double to that float in its prologue (this is exactly what GCC does). The
toolchain appears to keep the parameter as double in the type but bind the body
object without the float conversion, so the bits are reinterpreted. A `double x`
K&R parameter works, which isolates the bug to the missing float conversion.
Test: `r01_knr_float_param.c` (fails on toolchain, passes on oracle).
Suspected area: PH2-STD-SEMA `checkFunctionDefKR` / parameter lowering.

### D2 — `sizeof` of a dereferenced 2-D VLA rejected (r13)

For `int a[n][m]`, `sizeof(*a)` (operand type `int[m]`, variably modified) is
rejected with "not implemented: sizeof of variable-length type", while
`sizeof(a[0])` — the same type — is accepted. C11 6.5.3.4p2 requires sizeof of
any variably-modified operand to be evaluated at runtime. Test:
`r13_vla_sizeof_deref.c`. Suspected area: EXPR-P0 sizeof path only handles
direct VLA glvalues, not dereferenced pointers to VLA rows.

### D3 — 3-D VLA subscripting rejected (r14)

For `int a[n][m][k]` (all dimensions variable), `a[i][j][k]` and
`sizeof(a[0][0])` fail with "subscript of pointer to incomplete type". The same
program with a constant last dimension (`int a[n][m][4]`) works, and 2-D VLAs
work, so the array-of-VLA-rows lowering stops one level short. C11 6.5.2.1
requires subscripting a pointer to a (variably-modified) array element type.
Test: `r14_vla_3d_subscript.c`. Suspected area: EXPR-P0 / DECL-P0 VLA type
completion for depth ≥ 3.

### D4 — `sizeof` operand side effects skipped for VLA-typed operands (r15)

`size_t s = sizeof(a[i++]);` with `int a[n][m]`: C11 6.5.3.4p2 says the operand
is evaluated (side effects included) when its type is variably modified —
GCC/clang leave `i == 1`. The toolchain leaves `i == 0` (the 1-D case, operand
type `int`, correctly leaves `i == 0`, so the VLA-detection is off by one
"dimension of indirection"). Test: `r15_vla_sizeof_side_effect_row.c`.

### D5 — zero-length arrays rejected in strict mode without `-pedantic-errors` (r16)

`int x[0];` with plain `-std=c11` (no `-pedantic-errors`) is rejected with
"array size must be positive". Zero-length arrays are a GNU extension that
GCC/clang accept in all modes, emitting a pedwarn only under `-pedantic`
(`-pedantic-errors` turns it into an error). The toolchain's strict mode
over-rejects: the diagnostic should be a warning unless pedantic-errors is on.
Test: `r16_zero_array_strict.c`. Suspected area: the array-size check that
gates on "gnu" mode instead of on the pedantic flag.

### D6 — file-scope compound literal as static initializer rejected (r17)

`static struct P p = (struct P){1,2};` at file scope is rejected with
"initializer element is not a compile-time constant". Since C23 6.5.2.5p5 a
file-scope compound literal has static storage duration, so its address/value
is a valid address constant for static initialization (GCC 13 and clang accept;
the value is observable at runtime). Test: `r17_filescope_compound_literal.c`.
Suspected area: STD-SEMA static-initializer constant folding not covering
compound literals.

### D7 — `goto` into the scope of a variably-modified type accepted (r18)

`goto in; ... int a[n]; in: ;` is accepted without a diagnostic. C11 6.8.6.1p1
forbids jumping into the scope of a variably modified type; GCC/clang reject
("jump into scope of identifier with variably modified type"). This is a
missing constraint diagnostic, not a miscompile. Test: `r18_goto_vla_scope_fail.c`
(compile-fail; the toolchain accepts, so the test fails on the toolchain).

## Verified-correct areas (regression guards, all passing)

The following suspected problems were probed and found to behave correctly;
the tests remain as regression guards:

- Composite function types after an unprototyped declaration
  (`int f(); int f(int);` then calling `f(1.5)` — C11 6.7.6.3p15 / 6.2.7p3):
  correct, including the float→double promotion at the call (r02).
- A prototype declaration followed by a compatible K&R definition (r03), K&R
  with struct/unsigned-char/array parameters, K&R `main`, parenthesized
  declarators, implicit-int return type (r12).
- VLA parameter semantics: `int a[n][m]` row stride `m*sizeof(int)`,
  `sizeof(*a)` in the parameter's callee scope (r05), 2-D VLA indexing and
  sizeof (r06), `sizeof(int[n])` (r09), pointer-to-VLA-row initialization (r08).
- GNU zero-length arrays in GNU mode, including struct layout (r07).
- Address constants in static initializers: string-literal arithmetic,
  `&"abc"[1]`, casts (r09); pointer-difference correctly rejected as a static
  initializer (r11, compile-fail).
- Integer constant expression folding in enums: casts across types, conditional
  operator, `sizeof` (r10); division by zero in an ICE correctly rejected.
- The EXPR-P0 long-double NaN bit fix (`0x7FFFC000000000000000`) is consistent
  with the oracle's long-double NaN payload.

## Oracle caveat

The task asks for GCC/glibc-matching behavior, but no `gcc` binary is installed
on this runtime (only clang 15 from the Lean toolchain plus the freestanding
`tests/oracle_rt` runtime). All expected outputs were therefore validated
against bundled clang 15 in C11/C2x modes with the oracle runtime; where the
standard is unambiguous (K&R promotions, VLA sizeof, compound literals) clang
and GCC agree, but Leader's gcc-13 re-validation should confirm D1/D5/D6/D7
diagnostics text and the D4 side-effect rule on GCC as well.

## Summary

18 tests, 7 document confirmed defects (D1–D7), 11 are regression guards for
behavior that is already correct. No implementation files were touched.
