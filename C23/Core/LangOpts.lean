/-
  C23.Core.LangOpts — LOCKED CORE CONTRACT (phase 2, ELEC-500; Leader-owned).
  Language dialect and diagnostic options shared by every compiler stage.

  The driver (`C23/Driver/Options.lean`) builds one `LangOpts` from the command line and passes it to
  every stage: the preprocessor (`PP.PPConfig.opts`), the lexer (`Lex.convertTokensDiag`), the parser
  (`Parse.parseTranslationUnitDiags`), Sema (`Sema.analyzeDiags`), lowering/optimisation and the
  code generator (`CG.codegenWith`). Stages never read the command line themselves.

  Dialects (`-std=`): `c11` (201112L), `c17`/`c18` (201710L), `c23`/`c2x` (202311L), each with a GNU
  variant (`gnu11`, `gnu17`, `gnu23`). The default is `gnu23` (C23 with GNU extensions, like GCC 15):
  `__STDC_VERSION__` = 202311L and `__STRICT_ANSI__` is not defined. `-std=cNN` sets `gnu := false`
  (strict ISO mode: `__STRICT_ANSI__` is predefined, the `asm` keyword is not recognised, POSIX
  declarations are hidden in the standard headers unless a feature-test macro asks for them).

  Warnings: every warning a stage emits names a flag of `warnTable` and is filtered through
  `WarnOpts.diag?` (which also applies `-w`, `-Wno-…`, `-Werror`, `-Werror=…`). Pedantic
  (ISO-conformance) diagnostics use the flag `"pedantic"`: off by default, warnings with `-pedantic`,
  errors with `-pedantic-errors`. See docs/PHASE2.md §Diagnostics.
-/
import C23.Core.Basic

namespace C23

/-- ISO C revision selected with `-std=`. -/
inductive CStd where
  | c11
  | c17
  | c23
  deriving Repr, BEq, Inhabited, DecidableEq

/-- Value of `__STDC_VERSION__` (without the `L` suffix). -/
def CStd.stdcVersion : CStd → Nat
  | .c11 => 201112
  | .c17 => 201710
  | .c23 => 202311

/-- Warning-related command-line state. Flag names are stored WITHOUT the `-W` prefix. -/
structure WarnOpts where
  /-- `-Wall` -/
  wall : Bool := false
  /-- `-Wextra` (also spelled `-W`) -/
  wextra : Bool := false
  /-- `-pedantic` / `-Wpedantic` -/
  pedantic : Bool := false
  /-- `-pedantic-errors` (implies the pedantic diagnostics, as errors) -/
  pedanticErrors : Bool := false
  /-- `-Werror` -/
  werror : Bool := false
  /-- `-w`: suppress every warning (errors are unaffected) -/
  suppressAll : Bool := false
  /-- `-Wfoo` given explicitly (enables `foo` even if it is in no group that is on) -/
  enabled : List String := []
  /-- `-Wno-foo` -/
  disabled : List String := []
  /-- `-Werror=foo` (enables `foo` and makes it an error) -/
  asError : List String := []
  /-- `-Wno-error=foo` -/
  notError : List String := []
  /-- `-Wfatal-errors`: stop after the first error -/
  fatalErrors : Bool := false
  /-- `-fmax-errors=N` (0 = unlimited) -/
  maxErrors : Nat := 0
  /-- `-fpermissive`: the "permerror" warnings (see `permerrorFlags`) are reported as warnings -/
  permissive : Bool := false
  deriving Repr, BEq, Inhabited

/-- Options shared by all compiler stages. -/
structure LangOpts where
  std : CStd := .c23
  /-- GNU dialect (`-std=gnuNN`, and the default). `false` = strict ISO (`-std=cNN`). -/
  gnu : Bool := true
  warn : WarnOpts := {}
  /-- `-g` (any level except `-g0`): emit DWARF line tables (docs/PHASE2.md §Debug). -/
  debug : Bool := false
  /-- `-O0` = 0, `-O1`/`-Og`/`-Os`/`-Oz` = 1, `-O2`/`-O3`/`-Ofast` = 2. -/
  optLevel : Nat := 0
  /-- `-fPIC`/`-fpic` (phase-2 P3; until implemented the driver warns and ignores it). -/
  pic : Bool := false
  /-- `-fPIE`/`-fpie`/`-pie` (phase-2 P3). -/
  pie : Bool := false
  /-- Real thread-local storage for `thread_local` objects (`%fs`-relative, `.tdata`/`.tbss`,
      PT_TLS). On by default since the phase-2 integration (FIX-P2-MAN32); `-ftls-model=local-exec`
      and `initial-exec` are accepted and select the (only) local-exec model. -/
  tls : Bool := true
  deriving Repr, BEq, Inhabited

def LangOpts.isC23 (o : LangOpts) : Bool := o.std == .c23
/-- `true` before C23 (`-std=c11`/`c17`/`gnu11`/`gnu17`). -/
def LangOpts.preC23 (o : LangOpts) : Bool := o.std != .c23
/-- Strict ISO mode (`__STRICT_ANSI__`). -/
def LangOpts.strict (o : LangOpts) : Bool := !o.gnu
def LangOpts.stdcVersion (o : LangOpts) : Nat := o.std.stdcVersion

/-- Canonical `-std=` spelling of the dialect (`gnu23`, `c17`, ...). -/
def LangOpts.stdName (o : LangOpts) : String :=
  (if o.gnu then "gnu" else "c") ++ (match o.std with | .c11 => "11" | .c17 => "17" | .c23 => "23")

/-- Which options turn a warning on (GCC semantics, simplified). -/
inductive WarnGroup where
  /-- on unless `-w` / `-Wno-flag` -/
  | onByDefault
  /-- `-Wall` -/
  | wall
  /-- `-Wextra` -/
  | wextra
  /-- only `-Wflag` -/
  | explicit
  /-- `-pedantic` / `-pedantic-errors` -/
  | pedantic
  deriving Repr, BEq, Inhabited, DecidableEq

structure WarnSpec where
  flag : String
  group : WarnGroup
  deriving Repr, BEq, Inhabited

/-- Every warning flag the compiler knows (the driver rejects unknown `-Wfoo` with a warning,
    like GCC's "unrecognized command-line option"). A flag listed here need not be implemented
    yet; docs/PHASE2.md and doc/invoke-warning.texi say which ones produce diagnostics. -/
def warnTable : List WarnSpec :=
  let mk (g : WarnGroup) (fs : List String) : List WarnSpec := fs.map (fun f => { flag := f, group := g })
  mk .onByDefault ["overflow", "div-by-zero", "shift-count-overflow", "shift-count-negative",
    "int-conversion", "incompatible-pointer-types", "pointer-to-int-cast", "int-to-pointer-cast",
    "return-local-addr", "discarded-qualifiers", "discarded-array-qualifiers", "deprecated-declarations",
    "cpp", "unused-result", "attributes", "builtin-declaration-mismatch", "implicit-function-declaration",
    "implicit-int", "return-mismatch", "endif-labels", "excess-initializers", "multichar",
    "builtin-macro-redefined", "address-of-packed-member", "incompatible-function-pointer-types",
    "constant-conversion", "unsupported-option", "unknown-attributes", "duplicate-decl-specifier",
    "missing-declarations-extern", "old-style-cast-qual", "designated-init", "int-to-enum",
    "deprecated-non-prototype", "pointer-compare", "array-parameter", "free-nonheap-object",
    "declaration-missing-parameter-type",
    "stringop-overflow", "lto-type-mismatch", "inline-asm", "psabi",
    "format", "format-extra-args", "format-zero-length", "format-overflow", "format-truncation",
    "nonnull"] ++
  mk .wall ["unused-variable", "unused-but-set-variable", "unused-function", "unused-label",
    "unused-value", "unused-local-typedefs", "return-type", "parentheses", "uninitialized",
    "maybe-uninitialized", "char-subscripts", "comment", "switch", "enum-compare", "address",
    "bool-compare", "bool-operation", "logical-not-parentheses", "misleading-indentation",
    "pointer-sign", "sequence-point", "array-bounds", "restrict", "main", "dangling-else",
    "int-in-bool-context", "unknown-pragmas", "missing-braces", "strict-aliasing", "frame-address",
    "tautological-compare", "sizeof-pointer-div", "sizeof-pointer-memaccess", "memset-elt-size",
    "self-assign", "unused"] ++
  mk .wextra ["unused-parameter", "unused-but-set-parameter", "sign-compare",
    "missing-field-initializers", "type-limits", "empty-body", "implicit-fallthrough",
    "old-style-declaration", "override-init", "missing-parameter-type", "cast-function-type",
    "clobbered", "ignored-qualifiers", "shift-negative-value", "string-compare", "enum-conversion",
    "absolute-value", "extra"] ++
  mk .explicit ["shadow", "conversion", "sign-conversion", "float-conversion", "float-equal",
    "cast-qual", "cast-align", "missing-prototypes", "strict-prototypes", "old-style-definition",
    "vla", "declaration-after-statement", "pointer-arith", "undef", "unused-macros",
    "format-nonliteral", "format-security", "format-signedness", "format-y2k", "switch-default",
    "switch-enum", "redundant-decls", "nested-externs", "inline", "long-long", "write-strings",
    "bad-function-cast", "double-promotion", "missing-include-dirs", "padded", "packed",
    "unreachable-code", "unused-const-variable", "jump-misses-init", "null-dereference", "alloca",
    "aggregate-return", "missing-variable-declarations", "c11-c23-compat", "c99-c11-compat",
    "traditional", "date-time", "trampolines", "stack-usage", "vla-larger-than",
    "duplicated-cond", "duplicated-branches", "logical-op", "init-self", "missing-noreturn",
    "suggest-attribute=noreturn", "suggest-attribute=format", "error"] ++
  mk .pedantic ["pedantic"]

def warnSpec? (flag : String) : Option WarnSpec := warnTable.find? (·.flag == flag)
def isKnownWarning (flag : String) : Bool := (warnSpec? flag).isSome

/-- Is the warning `flag` enabled by these options? Unknown flags are never enabled. -/
def WarnOpts.isEnabled (w : WarnOpts) (flag : String) : Bool :=
  if w.suppressAll then false
  else if w.disabled.contains flag then false
  else if w.enabled.contains flag || w.asError.contains flag then true
  else match (warnSpec? flag).map (·.group) with
    | some WarnGroup.onByDefault => true
    | some WarnGroup.wall => w.wall
    | some WarnGroup.wextra => w.wextra
    | some WarnGroup.pedantic => w.pedantic || w.pedanticErrors
    | some WarnGroup.explicit => false
    | none => false

/-- Warnings that are errors by default, as in GCC 14 ("permerrors"): reported as errors unless
    `-fpermissive` or `-Wno-error=<flag>` is given (`-Wno-<flag>` disables them entirely). -/
def permerrorFlags : List String :=
  ["incompatible-pointer-types", "int-conversion", "implicit-function-declaration", "implicit-int",
   "return-mismatch", "declaration-missing-parameter-type"]

/-- Would an enabled warning `flag` be reported as an error? -/
def WarnOpts.isError (w : WarnOpts) (flag : String) : Bool :=
  (flag == "pedantic" && w.pedanticErrors) || w.asError.contains flag ||
    (w.werror && !w.notError.contains flag) ||
    (permerrorFlags.contains flag && !w.permissive && !w.notError.contains flag)

/-- The diagnostic to report for warning `flag` at `loc`, or `none` when the warning is off.
    This is the ONLY way stages should create warnings (docs/PHASE2.md §Diagnostics). -/
def WarnOpts.diag? (w : WarnOpts) (flag : String) (loc : SrcLoc) (msg : String) : Option Diag :=
  if !w.isEnabled flag then none
  else
    let err := w.isError flag
    some { loc := loc, msg := msg, flag := some flag,
           severity := if err then .error else .warning, promoted := err }

/-- ISO-conformance diagnostic (`-pedantic` / `-pedantic-errors`), e.g. a C23 feature used with
    `-std=c11`: `none` unless one of the two options is given. -/
def WarnOpts.pedantic? (w : WarnOpts) (loc : SrcLoc) (msg : String) : Option Diag :=
  w.diag? "pedantic" loc msg

/-- Apply `-fmax-errors` / `-Wfatal-errors` to an ordered diagnostic list: keep everything up to and
    including the N-th error (N = 1 with `-Wfatal-errors`). -/
def WarnOpts.truncate (w : WarnOpts) (ds : Array Diag) : Array Diag := Id.run do
  let limit := if w.fatalErrors then 1 else w.maxErrors
  if limit == 0 then return ds
  let mut out : Array Diag := #[]
  let mut errs := 0
  for d in ds do
    if errs ≥ limit then break
    out := out.push d
    if d.isError then errs := errs + 1
  return out

end C23
