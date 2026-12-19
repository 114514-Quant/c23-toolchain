/-
  Tests.Unit.Impl.W2_PSTMT — implementer-owned unit tests of task W2-PSTMT (group "impl-w2-pstmt").
  Focused tests for the statement parser: all statement forms, C23 label positions, block scopes,
  function-definition parameter scope. Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_PSTMT
open C23 C23.Test

def toks (src : String) : CResult (Array Token) := do
  Lex.convertTokens (← Lex.ppTokenize "t.c" src)

def tu (src : String) : CResult C23.AST.TranslationUnit := do
  Parse.parseTranslationUnit (← toks src)

/-- Does `src` parse as a translation unit? -/
def ok (src : String) : Bool := (tu src).toBool

/-- Body of the first function definition of `src`. -/
def body (src : String) : CResult C23.AST.Stmt := do
  match tu src with
  | .ok t => match t.decls.head? with
    | some (.funcDef _ _ _ b _) => pure b
    | _ => fail "not a function definition"
  | .error d => throw d

/-- The single block item of a function whose body is exactly `{ item }`. -/
def soleItem (src : String) : CResult C23.AST.BlockItem := do
  match ← body src with
  | .compound [it] _ => pure it
  | _ => fail "not a single-item compound"

/-- `src` must NOT parse as a translation unit. -/
def rej (name : String) (src : String) : Case :=
  eqStr name (fun _ => if ok src then "parsed" else "rejected") "rejected"

/-- `src` must parse as a translation unit. -/
def acc (name : String) (src : String) : Case := check name (fun _ => ok src)

/-- The body of `src` is a compound holding exactly one statement matching `p`. -/
def bodyIs (p : C23.AST.Stmt → Bool) (src : String) : Bool :=
  match body src with
  | .ok (.compound [(.stmt s)] _) => p s
  | _ => false

/-- Parse `src` with explicit language options; the diagnostics (or the hard error). -/
def diagsO (src : String) (opts : LangOpts) : Array Diag :=
  match toks src with
  | .error d => #[d]
  | .ok t => match Parse.parseTranslationUnitDiags t opts with
    | .ok (_, ds) => ds
    | .error d => #[d]

/-- Does `src` parse cleanly (no error diagnostics) under `opts`? -/
def okO (src : String) (opts : LangOpts) : Bool := !(diagsO src opts).any (·.isError)

/-- Any pedantic diagnostic for `src` under `opts`? -/
def pedanticIn (src : String) (opts : LangOpts) : Bool := (diagsO src opts).any (·.flag == some "pedantic")

def gnu23 : LangOpts := {}
def c11ped : LangOpts := { std := .c11, warn := { pedantic := true } }

/-- The single statement of `src`'s one-statement function body is an asm statement. -/
def asmOf (src : String) : CResult AST.AsmStmt := do
  match ← body src with
  | .compound [(.stmt (.asm a _))] _ => pure a
  | _ => fail "not a single asm statement"

def cases : List Case := [
    --! ### iteration statements
    check "for: declaration init shape" (fun _ =>
      bodyIs (fun | .for_ _ (.decl _) _ _ _ _ => true | _ => false) "void f(void) { for (int i = 0; i < 3; i = i + 1) ; }"),
    check "for: expression init shape" (fun _ =>
      bodyIs (fun | .for_ _ (.expr _) _ _ _ _ => true | _ => false) "void f(void) { for (i = 0; i < 3; i = i + 1) ; }"),
    check "for: empty clauses shape" (fun _ =>
      bodyIs (fun | .for_ _ .none none none _ _ => true | _ => false) "void f(void) { for (;;) ; }"),
    acc "for: nested declaration inits" "void f(void) { for (int i = 0; i < 3; i = i + 1) for (int j = 0; j < 3; j = j + 1) ; }",
    check "while and do-while shapes" (fun _ =>
      match body "void f(void) { while (1) { do ; while (0); } }" with
      | .ok (.compound [(.stmt (.while_ _ _ (.compound [(.stmt (.doWhile _ _ _ _))] _) _))] _) => true
      | _ => false),

    --! ### selection statements
    check "if else shape" (fun _ =>
      bodyIs (fun | .if_ _ _ _ (some _) _ => true | _ => false) "void f(void) { if (1) ; else ; }"),
    check "dangling else binds to nearest if" (fun _ =>
      bodyIs (fun
        | .if_ _ _ (.if_ _ _ _ (some _) _) none _ => true
        | _ => false) "void f(void) { if (1) if (2) ; else ; }"),
    check "switch case default shape" (fun _ =>
      match body "void f(void) { switch (x) { case 1: return 1; default: return 0; } }" with
      | .ok (.compound [(.stmt (.switch_ _ _ (.compound [(.stmt (.case_ _ _ _)), (.stmt (.default_ _ _))] _) _))] _) => true
      | _ => false),

    --! ### labels and jumps
    check "label in block position is a block item" (fun _ =>
      match body "void f(void) { lab: ; }" with
      | .ok (.compound [(.label "lab" _ _), .stmt _] _) => true
      | _ => false),
    check "label in statement position is a labeled statement" (fun _ =>
      bodyIs (fun | .if_ _ _ (.labeled "lab" _ _ _) none _ => true | _ => false) "void f(void) { if (1) lab: ; }"),
    acc "multiple labels" "void f(void) { lab1: lab2: return 0; }",
    acc "label at end of block" "void f(void) { goto lab; lab: }",
    check "goto shape" (fun _ =>
      bodyIs (fun | .goto_ "end" _ => true | _ => false) "void f(void) { goto end; }"),
    check "break and continue shapes" (fun _ =>
      match body "void f(void) { while (1) { break; continue; } }" with
      | .ok (.compound [(.stmt (.while_ _ _ (.compound [(.stmt (.break_ _)), (.stmt (.continue_ _))] _) _))] _) => true
      | _ => false),
    check "return void shape" (fun _ =>
      bodyIs (fun | .return_ none _ => true | _ => false) "void f(void) { return; }"),

    --! ### scopes
    check "parameter shadows a typedef name in the body" (fun _ =>
      not (ok "typedef int T; int f(int T) { T x; }") && ok "typedef int T; int f(int T) { int x; return 0; }"),
    acc "block declaration shadows a typedef name" "typedef int T; int f(void) { int T; T = 1; return 0; }",
    check "empty block" (fun _ =>
      match body "void f(void) { }" with
      | .ok (.compound [] _) => true
      | _ => false),

    --! ### rejections
    rej "reject if without parens" "void f(void) { if 1 return 0; }",
    rej "reject while without parens" "void f(void) { while 1 ; }",
    rej "reject for without body" "void f(void) { for (;;) }",
    rej "reject while without body" "void f(void) { while (1) }",
    rej "reject case without colon" "void f(void) { switch (x) { case 1 return 1; } }",
    rej "reject switch without parens" "void f(void) { switch x { case 1: return 1; } }",
    rej "reject goto without label" "void f(void) { goto; }",
    rej "reject goto number" "void f(void) { goto 1; }",
    rej "reject unbalanced braces" "void f(void) { { }",
    rej "reject else without if" "void f(void) { else return 1; }",
    rej "reject do without while" "void f(void) { do return 1; }",
    rej "reject if with declaration body" "void f(void) { if (1) int x = 1; return 0; }",

    --! ### GNU asm statements (PH2-STD-PARSE)
    check "asm: basic shape" (fun _ =>
      match asmOf "void f(void) { asm(\"nop\"); }" with
      | .ok a => a.template == "nop" && a.basic && !a.isVolatile && a.outputs.isEmpty
      | _ => false),
    check "asm: volatile qualifier" (fun _ =>
      match asmOf "void f(void) { asm volatile (\"nop\"); }" with
      | .ok a => a.isVolatile && a.basic
      | _ => false),
    check "asm: volatile inline goto qualifiers" (fun _ =>
      match asmOf "void f(void) { asm volatile inline goto (\"jnz %l0\" : : : : lab); }" with
      | .ok a => a.isVolatile && a.isInline && a.isGoto && a.labels == ["lab"]
      | _ => false),
    check "asm: __asm__ spelling" (fun _ =>
      match asmOf "void f(void) { __asm__(\"nop\"); }" with
      | .ok a => a.template == "nop"
      | _ => false),
    check "asm: adjacent string literals concatenate" (fun _ =>
      match asmOf "void f(void) { asm(\"mo\" \"v %eax, %ebx\"); }" with
      | .ok a => a.template == "mov %eax, %ebx"
      | _ => false),
    check "asm: output and input operands" (fun _ =>
      match asmOf "void f(void) { asm(\"mov %0, %1\" : \"=r\"(x) : \"r\"(y)); }" with
      | .ok a => a.outputs.length == 1 && a.inputs.length == 1
                 && a.outputs.head?.get!.constraint == "=r"
                 && a.inputs.head?.get!.constraint == "r"
                 && !a.basic
      | _ => false),
    check "asm: named operands" (fun _ =>
      match asmOf "void f(void) { asm(\"add %1, %0\" : [out] \"=r\"(x) : [in] \"r\"(y)); }" with
      | .ok a => a.outputs.head?.get!.name == some "out" && a.inputs.head?.get!.name == some "in"
      | _ => false),
    check "asm: clobbers" (fun _ =>
      match asmOf "void f(void) { asm(\"\" : : : \"memory\", \"cc\"); }" with
      | .ok a => a.clobbers == ["memory", "cc"]
      | _ => false),
    check "asm: goto labels" (fun _ =>
      match asmOf "void f(void) { asm goto (\"jmp %l0\" : : : : a, b); }" with
      | .ok a => a.isGoto && a.labels == ["a", "b"]
      | _ => false),
    check "asm: file-scope asm is an external declaration" (fun _ =>
      match tu "asm(\".text\");" with
      | .ok t => match t.decls.head? with | some (.asm _ _) => true | _ => false
      | _ => false),
    check "asm: rename after declarator parses" (fun _ =>
      okO "int x __asm__(\"myx\") = 1;" gnu23 && okO "int f(void) __asm__(\"myf\");" gnu23),

    --! ### C23 label positions and GNU attributes on labels (PH2-STD-PARSE)
    check "label: carries gnu attribute" (fun _ =>
      match body "void f(void) { lab: __attribute__((unused)) ; }" with
      | .ok (.compound [(.label _ as _), .stmt _] _) => as.any (·.name == "unused")
      | .ok (.compound [(.stmt (.labeled _ attrs _ _))] _) => attrs.any (·.name == "unused")
      | _ => false),
    check "label: before a declaration is fine in C23" (fun _ =>
      !pedanticIn "void f(void) { lab: int x; }" gnu23),
    check "label: before a declaration is pedantic in C11" (fun _ =>
      pedanticIn "void f(void) { lab: int x; }" c11ped),
    check "label: at end of compound is pedantic in C11" (fun _ =>
      pedanticIn "void f(void) { goto lab; lab: }" c11ped),
    check "attr: fallthrough on an empty statement parses" (fun _ =>
      okO "void f(void) { __attribute__((fallthrough)); }" gnu23)
  ]

def group : Group := { name := "impl-w2-pstmt", cases := cases }

end Tests.Unit.Impl.W2_PSTMT
