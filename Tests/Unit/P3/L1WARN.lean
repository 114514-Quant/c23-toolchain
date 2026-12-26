/-
  Tests.Unit.P3.L1WARN — unit tests of task PH3-L1-WARN (group "p3-l1warn", ELEC-500 Known
  Limitations L1): default warnings (-Wmultichar, -Woverflow, -Wreturn-local-addr), the format
  family options (-Wformat / -Wno-format act on the whole family), attribute diagnostics
  (-Wdeprecated-declarations, -Wnonnull, -Wunused-result), and warning-before-error reporting.
  Case names must start with the prefix "p3-l1warn:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.L1WARN
open C23 C23.Test

/-! ## Helpers -/

/-- Parse and analyse `src` with the driver options `args`; the diagnostics. -/
private def diagsOf (src : String) (args : List String := []) : List Diag :=
  let opts : LangOpts := match C23.Driver.parseArgs args with
    | .ok o => o.lang
    | .error _ => {}
  match (do
    let pps ← C23.Lex.ppTokenizeWith opts "t.c" src
    let toks ← C23.Lex.convertTokens pps
    let (ast, pdiags) ← C23.Parse.parseTranslationUnitDiags toks opts
    if pdiags.any (·.isError) then pure pdiags
    else match C23.Sema.analyzeDiags ast opts "" with
      | .ok (_, sd) => pure (pdiags ++ sd)
      | .error e => pure (pdiags.push e)) with
  | .ok d => d.toList
  | .error e => [e]

/-- The warning flags (`-W` names, without the prefix) of `src`. -/
private def flagsOf (src : String) (args : List String := []) : List String :=
  diagsOf src args |>.filterMap (·.flag)

/-- `src` produces a diagnostic controlled by `flag`. -/
private def hasFlag (flag : String) (src : String) (args : List String := []) : Bool :=
  flagsOf src args |>.any (· == flag)

/-- `src` produces no diagnostic controlled by `flag`. -/
private def noFlag (flag : String) (src : String) (args : List String := []) : Bool :=
  !(hasFlag flag src args)

/-- `src` compiles without any diagnostic at all. -/
private def clean (src : String) (args : List String := []) : Bool :=
  (diagsOf src args).isEmpty

def checkB (name : String) (b : Bool) (msg : String := "condition is false") : Case :=
  check name (fun _ => b) msg

/-- `f` holds on the options parsed from `args`. -/
def okP (f : C23.Driver.Options → Bool) (args : List String) : Bool :=
  match C23.Driver.parseArgs args with
  | .ok o => f o
  | .error _ => false

def cases : List Case := [
  -- ### -Wmultichar (default on)
  check "p3-l1warn: multichar warns on 'ab'" (fun _ => hasFlag "multichar" "int c = 'ab';") "expected -Wmultichar",
  check "p3-l1warn: multichar warns on 'abc'" (fun _ => hasFlag "multichar" "int c = 'abc';") "expected -Wmultichar",
  check "p3-l1warn: multichar silent on 'a'" (fun _ => noFlag "multichar" "int c = 'a';") "expected no -Wmultichar",
  check "p3-l1warn: multichar silent on escapes" (fun _ =>
    noFlag "multichar" "int c = '\\n';" && noFlag "multichar" "int c = '\\x41';" &&
    noFlag "multichar" "int c = '\\101';" && noFlag "multichar" "int c = '\\0';" &&
    noFlag "multichar" "int c = '\\'';" && noFlag "multichar" "int c = '\\\\';") "expected no -Wmultichar for escapes",
  check "p3-l1warn: multichar silent on prefixed literals" (fun _ =>
    noFlag "multichar" "int c = u'ab';" && noFlag "multichar" "int c = U'ab';" &&
    noFlag "multichar" "int c = L'ab';") "expected no plain -Wmultichar for u''/U''/L''",
  -- ### -Woverflow (default on)
  check "overflow: int addition overflows" (fun _ => hasFlag "overflow" "int main(void) { int x = 2147483647 + 1; return x; }") "expected -Woverflow",
  check "overflow: int multiplication overflows" (fun _ => hasFlag "overflow" "int main(void) { int x = 100000 * 100000; return x; }") "expected -Woverflow",
  check "overflow: in-range addition is silent" (fun _ => noFlag "overflow" "int main(void) { int x = 2000000000 + 100000000; }") "expected no -Woverflow",
  check "overflow: unsigned wraparound is silent" (fun _ => noFlag "overflow" "int main(void) { unsigned x = 4294967295u + 1u; return (int) x; }") "expected no -Woverflow",
  check "overflow: plain constant is silent" (fun _ => clean "int x = 2147483647;") "expected no diagnostic",
  check "overflow: negated operand folds" (fun _ =>
    hasFlag "overflow" "int main(void) { int x = 2147483647 - -1; return x; }") "expected -Woverflow with a negated operand",
  check "overflow: parenthesised sum inside unary minus" (fun _ =>
    hasFlag "overflow" "int main(void) { int x = -(2147483647 + 1); return 0; }") "expected -Woverflow for the inner sum",
  -- ### -Wshift-count-negative (default on; PH3-FIX-WARN-EDGE)
  check "p3-l1warn: 1 << -1 warns shift-count-negative" (fun _ =>
    hasFlag "shift-count-negative" "int main(void) { int x = 1 << -1; return x; }") "expected -Wshift-count-negative",
  check "p3-l1warn: x >> -1 warns shift-count-negative" (fun _ =>
    hasFlag "shift-count-negative" "int f(int x) { return x >> -1; }") "expected -Wshift-count-negative",
  check "p3-l1warn: folded negative count warns" (fun _ =>
    hasFlag "shift-count-negative" "int f(int x) { return x << (1 - 2); }") "folded count 1 - 2 must warn",
  check "p3-l1warn: parenthesised negated count warns" (fun _ =>
    hasFlag "shift-count-negative" "int f(int x) { return x >> (-2); }") "parenthesised -2 must warn",
  check "p3-l1warn: unary plus count is silent" (fun _ =>
    noFlag "shift-count-negative" "int f(int x) { return x << +2; }") "unary + must not warn",
  check "p3-l1warn: nonnegative counts are silent" (fun _ =>
    noFlag "shift-count-negative" "int f(int x) { return (x << 3) + (x >> 1); }") "normal shifts must not warn",
  -- ### -Wreturn-local-addr (default on)
  check "return-local-addr: &local" (fun _ =>
    hasFlag "return-local-addr" "int *f(void) { int x = 0; return &x; }") "expected -Wreturn-local-addr",
  check "return-local-addr: local array decay" (fun _ =>
    hasFlag "return-local-addr" "int *f(void) { int a[2] = {0, 0}; return a; }") "expected -Wreturn-local-addr",
  check "return-local-addr: pointer to local" (fun _ =>
    hasFlag "return-local-addr" "int *f(void) { int x = 0; int *p = &x; return p; }") "expected -Wreturn-local-addr",
  check "return-local-addr: static is fine" (fun _ =>
    noFlag "return-local-addr" "int *f(void) { static int x = 0; return &x; }") "expected no -Wreturn-local-addr",
  check "return-local-addr: global is fine" (fun _ =>
    noFlag "return-local-addr" "int g; int *f(void) { return &g; }") "expected no -Wreturn-local-addr",
  check "return-local-addr: parameter is fine" (fun _ =>
    noFlag "return-local-addr" "int *f(int *p) { return p; }") "expected no -Wreturn-local-addr",
  -- ### attribute diagnostics (default on)
  check "attr: deprecated reference warns" (fun _ =>
    hasFlag "deprecated-declarations"
      "__attribute__((deprecated)) int old(void) { return 1; }\nint f(void) { return old(); }") "expected -Wdeprecated-declarations",
  check "attr: deprecated with message" (fun _ =>
    hasFlag "deprecated-declarations"
      "[[deprecated(\"gone\")]] int old(void);\nint f(void) { return old(); }") "expected -Wdeprecated-declarations",
  check "attr: deprecated declaration alone is silent" (fun _ =>
    clean "__attribute__((deprecated)) int old(void) { return 1; }") "expected no diagnostic",
  check "attr: nodiscard discarded result warns" (fun _ =>
    hasFlag "unused-result" "[[nodiscard]] int r(void) { return 1; }\nint f(void) { r(); return 0; }") "expected -Wunused-result",
  check "attr: warn_unused_result discarded result warns" (fun _ =>
    hasFlag "unused-result"
      "__attribute__((warn_unused_result)) int r(void) { return 1; }\nint f(void) { r(); return 0; }") "expected -Wunused-result",
  check "attr: (void) cast does not warn" (fun _ =>
    noFlag "unused-result"
      "[[nodiscard]] int r(void) { return 1; }\nint f(void) { (void) r(); return 0; }") "expected no -Wunused-result",
  check "attr: nonnull null argument warns" (fun _ =>
    hasFlag "nonnull"
      "__attribute__((nonnull)) void f(int *p);\nint main(void) { f(0); return 0; }") "expected -Wnonnull",
  check "attr: nonnull(1) only checks argument 1" (fun _ =>
    hasFlag "nonnull"
      "__attribute__((nonnull(1))) void f(int *p, int *q);\nint main(void) { f(0, 0); return 0; }") "expected -Wnonnull",
  check "attr: nonnull with a real pointer is silent" (fun _ =>
    noFlag "nonnull"
      "__attribute__((nonnull)) void f(int *p);\nint g;\nint main(void) { f(&g); return 0; }") "expected no -Wnonnull",
  -- ### -Wformat family options (driver state)
  checkB "p3-l1warn: -Wformat enables the whole family"
    (okP (fun o => ["format", "format-extra-args", "format-zero-length", "format-overflow",
      "format-truncation"].all (fun f => o.lang.warn.enabled.contains f)) ["-Wformat"])
    "expected all five family flags enabled",
  checkB "p3-l1warn: -Wno-format disables the whole family"
    (okP (fun o => ["format", "format-extra-args", "format-zero-length", "format-overflow",
      "format-truncation"].all (fun f => o.lang.warn.disabled.contains f)) ["-Wno-format"])
    "expected all five family flags disabled",
  checkB "p3-l1warn: -Wformat -Wno-format-extra-args keeps the rest"
    (okP (fun o =>
      o.lang.warn.enabled.contains "format" && !o.lang.warn.enabled.contains "format-extra-args")
      ["-Wformat", "-Wno-format-extra-args"])
    "expected format on, format-extra-args off",
  checkB "p3-l1warn: -Werror=format makes the family errors"
    (okP (fun o => ["format", "format-extra-args", "format-zero-length", "format-overflow",
      "format-truncation"].all (fun f => o.lang.warn.asError.contains f)) ["-Werror=format"])
    "expected all five family flags as errors",
  checkB "p3-l1warn: -Wno-format wins after -Wformat"
    (okP (fun o => !o.lang.warn.enabled.contains "format" && o.lang.warn.disabled.contains "format")
      ["-Wformat", "-Wno-format"])
    "expected format disabled",
  checkB "p3-l1warn: -Wformat wins after -Wno-format"
    (okP (fun o => o.lang.warn.enabled.contains "format" && !o.lang.warn.disabled.contains "format")
      ["-Wno-format", "-Wformat"])
    "expected format enabled"
]

def group : Group := { name := "p3-l1warn", cases := cases }

end Tests.Unit.P3.L1WARN
