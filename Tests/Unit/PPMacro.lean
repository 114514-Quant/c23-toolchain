/-
  Tests.Unit.PPMacro — unit test group "ppmac": macro expansion with an explicit macro table
  (no directives involved). Case names start with `ppmac:`.
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; W2-PPMAC must pass them).

  `expand` builds a macro table from `(name, params?, variadic, body)` and expands `src`;
  the result is the list of pp-token spellings (white space is not part of the contract here).
  Any error (too many/few arguments, unterminated invocation, …) yields `["ERROR"]`.
-/
import C23.Test.Unit
import C23.PP.Macro
import C23.Lex.PPTok

namespace Tests.Unit.PPMacro
open C23 C23.Lex C23.PP C23.Test

/-- Build a macro table from `(name, params?, variadic, body)` and expand `src`; returns the
    token spellings, or `["ERROR"]` on any error. -/
def expand (defs : List (String × Option (List String) × Bool × String)) (src : String) : List String :=
  let mk (d : String × Option (List String) × Bool × String) : CResult PP.MacroDef := do
    let (n, ps, va, body) := d
    let bt ← Lex.ppTokenize "def" body
    pure { name := n, params := ps, variadic := va, body := bt.map (fun t => { t with bol := false }) }
  match (do
    let ds ← defs.mapM mk
    let tbl : PP.MacroTable := ds.foldl (fun (m : PP.MacroTable) (d : PP.MacroDef) => m.insert d.name d) {}
    let toks ← Lex.ppTokenize "t.c" src
    C23.PP.expandTokens { macros := tbl } toks) with
  | .ok ts => ts.toList.map (·.text)
  | .error _ => ["ERROR"]

/-- Case asserting an expansion error. -/
def errCase (name : String) (defs : List (String × Option (List String) × Bool × String)) (src : String) : Case :=
  eq name (fun _ => expand defs src) ["ERROR"]

def cases : List Case := [
  -- object-like macros
  eq "ppmac: seed object-like" (fun _ => expand [("N", none, false, "42")] "int x = N;") ["int", "x", "=", "42", ";"],
  eq "ppmac: object-like twice" (fun _ => expand [("ONE", none, false, "1")] "ONE+ONE") ["1", "+", "1"],
  eq "ppmac: nested object-like" (fun _ => expand [("A", none, false, "B"), ("B", none, false, "1")] "A") ["1"],
  eq "ppmac: chain of three" (fun _ => expand [("A", none, false, "B"), ("B", none, false, "C"), ("C", none, false, "7")] "A") ["7"],
  eq "ppmac: self reference" (fun _ => expand [("X", none, false, "X")] "X") ["X"],
  eq "ppmac: self reference plus" (fun _ => expand [("A", none, false, "A+1")] "A") ["A", "+", "1"],
  eq "ppmac: indirect cycle" (fun _ => expand [("A", none, false, "B"), ("B", none, false, "A")] "A") ["A"],
  eq "ppmac: empty body between" (fun _ => expand [("E", none, false, "")] "a E b") ["a", "b"],
  eq "ppmac: empty body alone" (fun _ => expand [("E", none, false, "")] "E") [],
  eq "ppmac: not inside string" (fun _ => expand [("N", none, false, "42")] "\"N\"") ["\"N\""],
  eq "ppmac: not inside char const" (fun _ => expand [("N", none, false, "42")] "'N'") ["'N'"],
  eq "ppmac: no expansion inside identifier" (fun _ => expand [("A", none, false, "1")] "AB") ["AB"],
  eq "ppmac: body with string" (fun _ => expand [("S2", none, false, "\"hi\"")] "x S2") ["x", "\"hi\""],
  -- function-like macros
  eq "ppmac: function-like basic" (fun _ => expand [("F", some ["x"], false, "((x)+1)")] "F(2)") ["(", "(", "2", ")", "+", "1", ")"],
  eq "ppmac: identity" (fun _ => expand [("F", some ["x"], false, "x")] "F(1)") ["1"],
  eq "ppmac: name without parens" (fun _ => expand [("F", some ["x"], false, "x")] "F") ["F"],
  eq "ppmac: space before call" (fun _ => expand [("F", some ["x"], false, "x")] "F (1)") ["1"],
  eq "ppmac: empty argument" (fun _ => expand [("F", some ["x"], false, "[x]")] "F()") ["[", "]"],
  eq "ppmac: parenthesized argument" (fun _ => expand [("F", some ["x"], false, "x")] "F((1))") ["(", "1", ")"],
  eq "ppmac: two arguments" (fun _ => expand [("ADD", some ["a", "b"], false, "a+b")] "ADD(1,2)") ["1", "+", "2"],
  eq "ppmac: comma in parens is one arg" (fun _ => expand [("F", some ["x"], false, "x")] "F((a,b))") ["(", "a", ",", "b", ")"],
  eq "ppmac: nested invocation" (fun _ => expand [("F", some ["x"], false, "(x+1)")] "F(F(1))") ["(", "(", "1", "+", "1", ")", "+", "1", ")"],
  eq "ppmac: argument pre-expansion" (fun _ => expand [("A", none, false, "1"), ("F", some ["x"], false, "x+x")] "F(A)") ["1", "+", "1"],
  eq "ppmac: empty param list" (fun _ => expand [("EMPTY", some [], false, "x")] "EMPTY()") ["x"],
  eq "ppmac: empty param list no call" (fun _ => expand [("EMPTY", some [], false, "x")] "EMPTY") ["EMPTY"],
  -- stringize
  eq "ppmac: stringize identifier" (fun _ => expand [("S", some ["x"], false, "#x")] "S(hello)") ["\"hello\""],
  eq "ppmac: stringize two tokens" (fun _ => expand [("S", some ["x"], false, "#x")] "S(a b)") ["\"a b\""],
  eq "ppmac: stringize normalizes spaces" (fun _ => expand [("S", some ["x"], false, "#x")] "S(  a   b  )") ["\"a b\""],
  eq "ppmac: stringize empty" (fun _ => expand [("S", some ["x"], false, "#x")] "S()") ["\"\""],
  eq "ppmac: stringize string literal" (fun _ => expand [("S", some ["x"], false, "#x")] "S(\"q\")") ["\"\\\"q\\\"\""],
  -- paste
  eq "ppmac: paste identifiers" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(x,y)") ["xy"],
  eq "ppmac: paste numbers" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(1,2)") ["12"],
  eq "ppmac: paste operators" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(+,+)") ["++"],
  eq "ppmac: paste with empty right" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(x,)") ["x"],
  eq "ppmac: paste with empty left" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(,y)") ["y"],
  eq "ppmac: paste two empties" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(,)") [],
  eq "ppmac: paste blocks expansion" (fun _ => expand [("A", none, false, "1"), ("P", some ["a", "b"], false, "a##b")] "P(A,2)") ["A2"],
  eq "ppmac: triple paste" (fun _ => expand [("T", some ["x"], false, "x##1##2")] "T(a)") ["a12"],
  eq "ppmac: paste keyword" (fun _ => expand [("GLUE", some ["a", "b"], false, "a##b")] "GLUE(un,signed)") ["unsigned"],
  -- rescanning and recursion (C23 6.10.5 EXAMPLEs, adapted to an explicit table)
  eq "ppmac: rescan f(x*(a))" (fun _ => expand [("f", some ["a"], false, "f(x * (a))"), ("x", none, false, "3")] "f(2)") ["f", "(", "3", "*", "(", "2", ")", ")"],
  eq "ppmac: t(a) a[t(a)]" (fun _ => expand [("t", some ["a"], false, "a[t(a)]")] "t(1)") ["1", "[", "t", "(", "1", ")", "]"],
  eq "ppmac: z[0]" (fun _ => expand [("z", none, false, "z[0]")] "z") ["z", "[", "0", "]"],
  eq "ppmac: a[w]" (fun _ => expand [("m", some ["a"], false, "a[w]"), ("w", none, false, "0,1")] "m(i)") ["i", "[", "0", ",", "1", "]"],
  -- variadic macros
  eq "ppmac: __VA_ARGS__ three" (fun _ => expand [("V", some [], true, "f(__VA_ARGS__)")] "V(1,2,3)") ["f", "(", "1", ",", "2", ",", "3", ")"],
  eq "ppmac: __VA_ARGS__ empty" (fun _ => expand [("V", some [], true, "f(__VA_ARGS__)")] "V()") ["f", "(", ")"],
  eq "ppmac: __VA_ARGS__ comma" (fun _ => expand [("V", some [], true, "f(__VA_ARGS__)")] "V(,)") ["f", "(", ",", ")"],
  eq "ppmac: named variadic" (fun _ => expand [("V", some ["a"], true, "a __VA_ARGS__")] "V(x,y,z)") ["x", "y", ",", "z"],
  eq "ppmac: __VA_OPT__ empty" (fun _ => expand [("V3", some [], true, "f(__VA_OPT__(x))")] "V3()") ["f", "(", ")"],
  eq "ppmac: __VA_OPT__ nonempty" (fun _ => expand [("V3", some [], true, "f(__VA_OPT__(x))")] "V3(1)") ["f", "(", "x", ")"],
  -- errors
  errCase "ppmac: too many args" [("S", some ["x"], false, "#x")] "S(1,2)",
  errCase "ppmac: too few args" [("ADD", some ["a", "b"], false, "a+b")] "ADD(1)",
  errCase "ppmac: unterminated invocation" [("F", some ["x"], false, "x")] "F(1"
]

def group : Group := { name := "ppmac", cases := cases }

end Tests.Unit.PPMacro
