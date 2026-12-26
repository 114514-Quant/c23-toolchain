/-
  Tests.Unit.Impl.W2_PDECL — implementer-owned unit tests of task W2-PDECL (group "impl-w2-pdecl").
  Focused vectors for the declaration parser: declarator shapes, specifiers, typedef
  disambiguation, attributes, initializers, static_assert. Every case must pass.
-/
import C23
import C23.Test.Unit
import C23.Parse.Main
import C23.Core.ASTPrint
import C23.Lex.PPTok

namespace Tests.Unit.Impl.W2_PDECL
open C23 C23.Test

def gnu23 : LangOpts := {}
def c11 : LangOpts := { std := .c11 }
def c11ped : LangOpts := { std := .c11, gnu := false, warn := { pedantic := true } }
def gnu11ped : LangOpts := { std := .c11, warn := { pedantic := true } }

def group : Group := { name := "impl-w2-pdecl", cases := cases }
where
  toks (src : String) : CResult (Array Token) := do C23.Lex.convertTokens (← C23.Lex.ppTokenize "t.c" src)
  /-- Parse `src` with explicit language options; the parser diagnostics (or the hard error). -/
  diagsO (src : String) (opts : LangOpts) : Array Diag :=
    match toks src >>= (fun t => C23.Parse.parseTranslationUnitDiags t opts) with
    | .ok (_, ds) => ds
    | .error d => #[d]
  /-- Any pedantic diagnostic for `src` under `opts`? -/
  pedanticIn (src : String) (opts : LangOpts) : Bool := (diagsO src opts).any (·.flag == some "pedantic")
  /-- Short tag of the last external declaration parsed with `opts`. -/
  lastTag (src : String) (opts : LangOpts) : String :=
    match toks src >>= (fun t => C23.Parse.parseTranslationUnitDiags t opts) with
    | .ok (tu, _) =>
      match tu.decls.getLast? with
      | some (.funcDef _ _ d _ _) => "def " ++ dTag d.derived
      | some (.funcDefKR _ _ d kr _ _) => s!"kr {kr.length} " ++ dTag d.derived
      | some (.decl (.normal _ _ inits _)) =>
          "decl " ++ String.intercalate ";" (inits.map (fun i => dTag i.decl.derived))
      | some (.decl _) => "decl"
      | some (.asm _ _) => "asm"
      | _ => "other"
    | .error d => "ERROR: " ++ d.msg
  /-- Short tag of a derived-declarator list. -/
  dTag : List AST.Derived → String
    | ds => String.intercalate "|" (ds.map (fun
        | .funcOld ns _ => s!"old({ns})"
        | .func ps v _ => s!"func({ps.length}{if v then ",…" else ""})"
        | .array _ _ _ _ => "arr"
        | .pointer _ _ => "ptr"))
  /-- Explanation of the declarators of the last declaration in `src`. -/
  pd (src : String) : String :=
    match toks src >>= C23.Parse.parseTranslationUnit with
    | .ok t => match t.decls.getLast? with
      | some (.decl (.normal _ specs inits _)) =>
          "; ".intercalate (inits.map (fun i => AST.explainDeclarator specs i.decl))
      | some (.funcDef _ specs d _ _) => AST.explainDeclarator specs d
      | _ => "OTHER"
    | .error d => "ERROR: " ++ d.msg
  /-- Does `src` parse as a translation unit (default options)? -/
  ok (src : String) : Bool := (toks src >>= C23.Parse.parseTranslationUnit).toBool
  /-- Does `src` parse with `opts`? -/
  okO (src : String) (opts : LangOpts) : Bool :=
    (toks src >>= (fun t => C23.Parse.parseTranslationUnitDiags t opts)).toBool
  /-- Does any declaration in `src` carry the GNU attribute `name` on a declarator? -/
  gnuAttr (src : String) (name : String) : Bool :=
    match toks src >>= (fun t => C23.Parse.parseTranslationUnitDiags t gnu23) with
    | .ok (tu, _) => tu.decls.any (fun d =>
        match d with
        | .decl (.normal _ _ inits _) =>
          inits.any (fun i => i.decl.attrs.any (fun a => a.name == name))
        | _ => false)
    | .error _ => false
  acc (name : String) (src : String) : Case := check name (fun _ => ok src)
  rej (name : String) (src : String) : Case :=
    eqStr name (fun _ => if ok src then "parsed" else "rejected") "rejected"
  cases : List Case := [
    -- declarator shapes
    eqStr "w2pdecl: func returning pointer" (fun _ => pd "int *f(int);")
      "f: function(int) returning pointer to int",
    eqStr "w2pdecl: func returning ptr to ptr" (fun _ => pd "int **g(void);") "g: function() returning pointer to pointer to int",
    eqStr "w2pdecl: const volatile pointer" (fun _ => pd "int * const volatile p;") "p: const volatile pointer to int",
    eqStr "w2pdecl: ptr to const char" (fun _ => pd "const char *s;") "s: pointer to const char",
    eqStr "w2pdecl: array of ptr to func" (fun _ => pd "int (*a[3])(void);")
      "a: array[3] of pointer to function() returning int",
    eqStr "w2pdecl: ptr to func returning ptr to array" (fun _ => pd "int (*(*fp)(void))[3];")
      "fp: pointer to function() returning pointer to array[3] of int",
    eqStr "w2pdecl: bitint pointer" (fun _ => pd "unsigned _BitInt(8) *p;") "p: pointer to unsigned _BitInt(...)",
    eqStr "w2pdecl: typeof expr" (fun _ => pd "typeof_unqual(a) x;") "x: typeof_unqual(expr)",
    eqStr "w2pdecl: va list" (fun _ => pd "__builtin_va_list *p;") "p: pointer to __builtin_va_list",
    -- typedef disambiguation
    acc "w2pdecl: typedef then use" "typedef int T; T x;",
    acc "w2pdecl: typedef hidden by ordinary" "typedef int T; int f(void) { int T; T = 1; return T; }",
    acc "w2pdecl: typedef of anon struct" "typedef struct { int x; } T; T t;",
    -- initializers
    acc "w2pdecl: braced scalar init" "int x = { 1 };",
    acc "w2pdecl: designated array init" "int a[2] = { [1] = 5, [0] = 3 };",
    acc "w2pdecl: trailing comma in init list" "int a[2] = { 1, 2, };",
    acc "w2pdecl: field designator" "struct S { int x; } s = { .x = 1 };",
    acc "w2pdecl: nested brace init" "int a[2][2] = { { 1, 2 }, { 3, 4 } };",
    -- misc
    acc "w2pdecl: enum fixed underlying" "enum E : unsigned char { A } e;",
    acc "w2pdecl: static assert" "static_assert(1 > 0, \"ok\");",
    acc "w2pdecl: alignas" "alignas(8) int x;",
    acc "w2pdecl: static array param" "int f(int a[static 3], int b[*]);",
    rej "w2pdecl: reject trailing comma in params" "int f(int a,);",
    rej "w2pdecl: reject missing member semi" "struct S { int a };",
    rej "w2pdecl: reject missing initializer" "int x = ;",
    --! ### pre-C23 unprototyped declarators (PH2-STD-PARSE)
    eqStr "w2pdecl: C23 f() is a prototype" (fun _ => lastTag "int f();" gnu23) "decl func(0)",
    eqStr "w2pdecl: C11 f() is old-style" (fun _ => lastTag "int f();" c11) "decl old([])",
    eqStr "w2pdecl: C11 identifier list" (fun _ => lastTag "int f(a, b);" c11) "decl old([a, b])",
    eqStr "w2pdecl: C11 K&R definition" (fun _ => lastTag "int f(a, b) int a; char *b; { return 0; }" c11) "kr 2 old([a, b])",
    eqStr "w2pdecl: C11 K&R empty identifier list" (fun _ => lastTag "int f() { return 0; }" c11) "def old([])",
    check "w2pdecl: C23 rejects identifier list" (fun _ => (diagsO "int f(a, b);" gnu23).any (·.isError)),
    -- GNU attributes (PH2-STD-PARSE)
    check "w2pdecl: gnu attr after declarator" (fun _ => gnuAttr "int x __attribute__((packed));" "packed"),
    check "w2pdecl: gnu attr with args" (fun _ => gnuAttr "int x __attribute__((aligned(16)));" "aligned"),
    check "w2pdecl: gnu attr name stripped" (fun _ => gnuAttr "int x __attribute__((__packed__));" "packed"),
    check "w2pdecl: gnu attr before decl" (fun _ => okO "__attribute__((unused)) static int x;" gnu23),
    check "w2pdecl: gnu attr after struct keyword" (fun _ => okO "struct __attribute__((packed)) S { int a; } s;" gnu23),
    check "w2pdecl: gnu attr on member" (fun _ => okO "struct S { int a __attribute__((packed)); };" gnu23),
    check "w2pdecl: gnu attr after param list" (fun _ => okO "int f(void) __attribute__((noreturn)) { return 0; }" gnu23),
    check "w2pdecl: gnu attr after label" (fun _ => okO "void f(void) { lab: __attribute__((unused)) ; }" gnu23),
    check "w2pdecl: gnu attr empty statement" (fun _ => okO "void f(void) { __attribute__((unused)); }" gnu23),
    -- typeof before C23 (PH2-STD-PARSE)
    check "w2pdecl: typeof in C11 parses" (fun _ => okO "typeof(int) x;" c11ped),
    check "w2pdecl: typeof pedantic in strict C11" (fun _ => pedanticIn "typeof(int) x;" c11ped),
    check "w2pdecl: typeof accepted in gnu11" (fun _ => okO "typeof(int) x;" gnu11ped && !pedanticIn "typeof(int) x;" gnu11ped),
    -- pedantic diagnostics for C23-only syntax under -std=c11 -pedantic (PH2-STD-PARSE)
    check "w2pdecl: [[]] pedantic in C11" (fun _ => pedanticIn "[[deprecated]] int x;" c11ped),
    check "w2pdecl: [[]] fine in C23" (fun _ => !(pedanticIn "[[deprecated]] int x;" gnu23)),
    check "w2pdecl: empty init braces pedantic in C11" (fun _ => pedanticIn "int x = {};" c11ped),
    check "w2pdecl: enum fixed underlying pedantic in C11" (fun _ => pedanticIn "enum E : unsigned char { A } e;" c11ped),
    check "w2pdecl: static_assert without message pedantic in C11" (fun _ => pedanticIn "_Static_assert(1 > 0);" c11ped)
  ]

end Tests.Unit.Impl.W2_PDECL
