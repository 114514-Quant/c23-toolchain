# P2 cross-review: diagnostics & warnings (PH2-REV-DIAG)

Reviewer: Electra-GLM-Pi-8 (ELEC-560), 2026-12-17, repository commit `ca227dd` (main).

Scope: cross-review of the four phase-2 diagnostics tasks — **PH2-DRIVER** (driver
option handling, ELEC-502), **PH2-WARN-LINT** (`-Wall`/`-Wextra` lint warnings,
ELEC-503), **PH2-WARN-FORMAT** (`-Wformat` family, ELEC-504) and **PH2-TEST-DIAG**
(diagnostics conformance suite, ELEC-535) — against GCC 13 semantics, plus a new
regression/defect suite in `tests/c/p2/review/diag/`.

Method: every claim below was probed against the c23cc binary built from `ca227dd`
(`.lake/build/bin/c23cc --sysroot=build/sysroot`), and the expected behavior was
written from the GCC 13 manual and glibc behavior. The runtime has no gcc; the only
oracle available is the bundled clang 15 (`validate_tests.py` auto mode), so
c23cc-specific driver diagnostics are pinned with `// ORACLE: none` (same convention
as the existing `tests/c/p2/driver/` suite).

## Review status per task

| task | issue | state at review | verdict |
|---|---|---|---|
| PH2-DRIVER | ELEC-502 | done, accepted | solid; 33/33 suite tests pass; no defects found |
| PH2-TEST-DIAG | ELEC-535 | done, accepted | suite is good but 3 of its expectations are wrong or unimplementable (below) |
| PH2-WARN-LINT | ELEC-503 | in_progress | review deferred; on main, `Lint.lean` is a stub (`def lintTU (_opts) (_tu) := #[]`), so no `-Wall`/`-Wextra` warning exists yet |
| PH2-WARN-FORMAT | ELEC-504 | in_progress | review deferred; `LintFormat.lean` (558 lines) is committed and works end-to-end (38/38 `p2/diag` format tests pass) |

## Findings

Each finding: where it was observed, the evidence (actual c23cc output on `ca227dd`),
and the suggested fix. Findings F1–F4 and F6–F9 are defects in *other owners'* files
— per the task contract they are documented here, not fixed. F5 is a documentation
divergence (the code matches gcc; only a comment is wrong). F6–F8 are covered by new
tests in `tests/c/p2/review/diag/`.

| id | file / test | evidence | suggested fix |
|---|---|---|---|
| F1 | `tests/c/p2/diagconf/pedantic/c11_bin_lit_err.c`, `c17_bin_lit_err.c` | tests expect `[-Wpedantic]` in the *error* text; c23cc (like GCC) renders promoted pedantic errors as `[-Werror=pedantic]` (`error: binary constants are a C23 feature or GCC extension [-Werror=pedantic]`) | fix the two test regexes to `error: .*binary` (or `\\[-Werror=pedantic\\]`); the compiler is correct |
| F2 | c23cc parser (not owned) | `case 1 ... 5:` is a parse error (`expected ':' (at '...')`) in every mode incl. `-std=gnu11`/`gnu23`; GCC accepts it as a GNU extension. Makes `diagconf` `c11_case_range_warn` a COMPILE_ERROR | implement GNU case ranges in the parser + a `-Wpedantic` diagnostic in strict ISO modes |
| F3 | c23cc parser recovery (not owned) | only the first syntax error is reported: `int a = 1` + `int f(void){int x = ;}` yields one error (`expected ';'`), GCC reports both. `diagconf` `multi/parse_two`, `parse_three`, `lexer_and_parser`, `fatal/fmax_errors_2` fail | add parser-level error recovery (insert `;`/`)` tokens and continue) |
| F4 | c23cc Sema recovery (not owned) | a failed initializer still cascades: `int a = undeclared_a;` produces a second bogus `use of undeclared identifier 'a'`; GCC declares the name anyway | on error in an initializer, still declare the variable with an error type |
| F5 | `LangOpts.lean` comment (not owned) | the comment claims `-w` leaves errors "unaffected", but gcc 13 measured (`gcc -std=c11 -pedantic-errors -w` on `0b101`) exits 0 with no diagnostics — gcc's `-w` suppresses even `-pedantic-errors` promoted errors, and c23cc matches gcc | fix the comment in `LangOpts.lean` to match measured gcc behavior (owner: PH2-DRIVER/CLI) |
| F6 | c23cc `warnTable` (not owned) | `-Wformat` alone does not enable `format-extra-args`/`format-zero-length`, `-Wno-format` does not disable them, `-Werror=format` does not promote them: the family members are independent table entries with no parent/child relation; GCC treats them as a hierarchy | model the GCC sub-option hierarchy (enable/disable/promote with the parent) |
| F7 | informational | Sema wording is clang-style (`use of undeclared identifier`); GCC says `'x' undeclared (first use in this function)`. Many `diagconf` tests pin the current wording, so this is a deliberate divergence, not a defect | none (documented divergence) |
| F8 | informational | permerror flags (`int-conversion`, `incompatible-pointer-types`, `return-mismatch`, `implicit-int`) exist in `permerrorFlags` but Sema emits plain errors without the `[-Wflag]` suffix, so `-fpermissive`/`-Wno-error=` cannot demote them (only `implicit-function-declaration` is wired) | attach the flag suffix at the Sema emit sites |
| F9 | `c23cc` driver `-O` handling (not owned) | `-O4` is a hard error (`argument to '-O' is not a non-negative integer or a known level ('4')`); gcc 13 measured accepts `-O4` (equivalent to `-O3`, exit 0), clang warns first then treats it as `-O3` | accept `-O4`+ as an alias for `-O3` (or warn and clamp), owner: PH2-DRIVER/CLI |

## What works (verified, GCC-compatible)

- Driver option classes: unknown `-Wfoo` warns with `[-Wunsupported-option]`,
  `-Wno-…` unknown is silent (GCC-compatible), pass-through `-Wl,…`, dependency
  generation `-MMD`, `-fPIC` ("planned for phase 3"), unrecognized `-f…`/`-m…`,
  bad `-std` values, `-ansi`, bad `-O` levels all behave as the PH2-DRIVER suite
  pins them; `-std=iso9899:2017` spellings are accepted. One divergence: `-O4` is
  a hard error in c23cc while gcc 13 accepts it as `-O3` (finding F9).
- Warning priority machinery: `-w` beats `-Werror` and `-Werror=x`;
  `-Werror=x` enables `x` and promotes it; `-Wno-error=x` demotes; last of
  `-Werror=x`/`-Wno-error=x` wins; `-Werror` + `-Wno-error=x` demotes only `x`.
  All probed and pinned by the new tests.
- `-Wformat` family end-to-end (PH2-WARN-FORMAT work on main): 38/38 format tests
  pass, including `-Wno-format-*` and `-Werror=format-*` spellings.
- Pedantic diagnostics in pre-C23 modes: binary literals, `_BitInt`, `[[…]]`
  attributes all warn with `-Wpedantic` / error with `-pedantic-errors`, with the
  correct `[-Werror=pedantic]` suffix on promoted errors.

## Test results on ca227dd

- `tests/c/p2/driver` (PH2-DRIVER): 33/33 pass.
- `tests/c/diag/format` (PH2-WARN-FORMAT): 38/38 pass.
- `tests/c/p2/diagconf` (PH2-TEST-DIAG): 22/60 pass, 37 fail, 1 compile_error.
  All failures trace to the findings above (F1–F6) or to the still-missing
  `-Wall`/`-Wextra` implementation (PH2-WARN-LINT, in progress); none indicates a
  wrong *compiler* behavior beyond F2–F6.
- `tests/c/p2/review/diag` (new): 24 pass, 5 fail — the 5 are exactly the
  defect-evidence tests for F2–F6.

## Caveats

- The runtime oracle is clang 15, not GCC 13. Three tests
  (`ped-attr-c11`, `ped-attr-c11-warn`, `ped-wpedantic-spelling`) use `[[…]]`
  attributes in C11 mode, which GCC 13 accepts with a `-Wpedantic` warning but
  clang 15 rejects outright; `validate_tests.py` reports them as `unsupported`
  (not a failure). All GCC-behavior expectations were written from the GCC 13
  manual, not from the local clang.
- `-w` vs `-pedantic-errors`: measured on gcc 13, `-w` suppresses even
  `-pedantic-errors` promoted errors (exit 0, no diagnostics); clang 15 does the
  same. c23cc matches both, so the new `def-w-suppresses-pedantic-errors` test is
  a plain pin (`MODE: compile`, `ORACLE: none`); the diverging artifact is only
  the 'errors are unaffected' comment in `LangOpts.lean` (finding F5).
