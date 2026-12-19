/-
  Tests.Unit.Impl.W2_PPMAC — implementer-owned unit tests of task W2-PPMAC (group "impl-w2-ppmac").
  Focused tests for the macro expansion engine beyond the Wave-1 vectors: builtins
  (`__FILE__ __LINE__ __DATE__ __TIME__`), hide-set rescanning, `__VA_OPT__` variants, stringize
  escaping, paste validity, argument-count errors.
-/
import C23.Test.Unit
import C23.PP.Macro
import C23.Lex.PPTok

namespace Tests.Unit.Impl.W2_PPMAC
open C23 C23.Lex C23.PP C23.Test

/-- Build a macro table (plus the dynamic builtins) from `(name, params?, variadic, body)` and
    expand `src`; returns the token spellings, or `["ERROR"]` on any error. -/
def expand (defs : List (String × Option (List String) × Bool × String)) (src : String) : List String :=
  let mk (d : String × Option (List String) × Bool × String) : CResult PP.MacroDef := do
    let (n, ps, va, body) := d
    let bt ← Lex.ppTokenize "def" body
    pure { name := n, params := ps, variadic := va, body := bt }
  match (do
    let ds ← defs.mapM mk
    let tbl : PP.MacroTable := ds.foldl (fun (m : PP.MacroTable) (d : PP.MacroDef) => m.insert d.name d) {}
    let tbl := ["__FILE__", "__LINE__", "__DATE__", "__TIME__"].foldl
      (fun (m : PP.MacroTable) n => m.insert n { name := n, builtin := true }) tbl
    let toks ← Lex.ppTokenize "t.c" src
    PP.expandTokens { macros := tbl } toks) with
  | .ok ts => ts.toList.map (·.text)
  | .error _ => ["ERROR"]

/-- Case asserting an expansion error. -/
def errCase (name : String) (defs : List (String × Option (List String) × Bool × String)) (src : String) : Case :=
  eq name (fun _ => expand defs src) ["ERROR"]

def cases : List Case := [
  -- dynamic builtins
  eq "builtin: __FILE__" (fun _ => expand [] "__FILE__") ["\"t.c\""],
  eq "builtin: __LINE__ first line" (fun _ => expand [] "__LINE__") ["1"],
  eq "builtin: __LINE__ second line" (fun _ => expand [] "\n__LINE__") ["2"],
  eq "builtin: __DATE__" (fun _ => expand [] "__DATE__") ["\"Jan  1 2025\""],
  eq "builtin: __TIME__" (fun _ => expand [] "__TIME__") ["\"00:00:00\""],
  eq "builtin: inside body" (fun _ => expand [("HERE", none, false, "at __LINE__")] "x HERE")
    ["x", "at", "1"],
  -- hide sets and rescanning
  eq "hide: function-like self reference" (fun _ => expand [("f", some ["x"], false, "f(x)")] "f(1)")
    ["f", "(", "1", ")"],
  eq "hide: indirect function-like cycle" (fun _ =>
    expand [("f", some ["x"], false, "g(x)"), ("g", some ["x"], false, "f(x)")] "f(1)")
    ["f", "(", "1", ")"],
  eq "rescan: object-like expands to function-like name" (fun _ =>
    expand [("g", none, false, "f"), ("f", some ["x"], false, "[x]")] "g(3)")
    ["[", "3", "]"],
  -- variadic edges
  eq "va: named + empty varargs" (fun _ => expand [("V", some ["a"], true, "[a][__VA_ARGS__]")] "V(x)")
    ["[", "x", "]", "[", "]"],
  eq "va: __VA_OPT__ keeps __VA_ARGS__" (fun _ =>
    expand [("V", some [], true, "f(__VA_OPT__(__VA_ARGS__))")] "V(1,2)") ["f", "(", "1", ",", "2", ")"],
  eq "va: __VA_OPT__ nested macro" (fun _ =>
    expand [("A", none, false, "1"), ("V", some [], true, "__VA_OPT__(A)")] "V()") [],
  eq "va: __VA_OPT__ nested macro nonempty" (fun _ =>
    expand [("A", none, false, "1"), ("V", some [], true, "__VA_OPT__(A)")] "V(2)") ["1"],
  eq "va: stringize __VA_ARGS__" (fun _ => expand [("S", some [], true, "#__VA_ARGS__")] "S(a, b)")
    ["\"a, b\""],
  eq "va: too few args" (fun _ => expand [("V", some ["a", "b"], true, "a b")] "V(1)") ["ERROR"],
  -- stringize escaping
  -- §6.10.4.1p2 (C23 6.10.4.1): a `\` is inserted before each `"` and `\` *of a string literal
  -- or character constant*; a standalone `\` token keeps its spelling (C23 6.10.4.5 EXAMPLE 4:
  -- `str(: @\n)` gives `": @\n"`, not `": @\\n"`).
  eq "str: standalone backslash not escaped" (fun _ => expand [("S", some ["x"], false, "#x")] "S(a\\b)") ["\"a\\b\""],
eq "str: escape backslash in char const" (fun _ => expand [("S", some ["x"], false, "#x")] "S('\\n')") ["\"'\\\\n'\""],
  -- paste validity
  eq "paste: shift operator" (fun _ => expand [("G", some ["a", "b"], false, "a##b")] "G(<,<)") ["<<"],
  errCase "paste: invalid token" [("G", some ["a", "b"], false, "a##b")] "G(x,+)",
  -- argument passing across lines
  eq "args: span two lines" (fun _ => expand [("ADD", some ["a", "b"], false, "a+b")] "ADD(1,\n2)")
    ["1", "+", "2"],
  -- object-like body containing #
  eq "obj: lone hash in body" (fun _ => expand [("H", none, false, "#")] "H") ["#"],
  -- __VA_OPT__ in a non-variadic macro is an ordinary identifier
  eq "vaopt: plain ident when not variadic" (fun _ => expand [("F", some ["x"], false, "__VA_OPT__")] "F(1)")
    ["__VA_OPT__"]
]

def group : Group := { name := "impl-w2-ppmac", cases := cases }

end Tests.Unit.Impl.W2_PPMAC
