/-
  Tests.Unit.Impl.W2_PEXPR — implementer-owned unit tests of task W2-PEXPR (group "impl-w2-pexpr"),
  extended by task PH2-GNU-EXPR. Focused tests for the expression parser beyond the locked Wave-1
  vectors: cast/compound-literal recognition through the hooks, sizeof/alignof operand forms,
  _Generic, the va_arg/offsetof builtins, and precedence corners; plus the GNU expression
  extensions (statement expressions, `__alignof__` on an expression, the expression builtins) at
  the parse level and through parse+sema. Every case must pass.

  Note: cases avoid constructs whose acceptance depends on other tasks' modules that are still
  stubs on main at the time of writing (W2-LIT: non-decimal integer/floating/character constants
  and string escapes; W2-PDECL: pointer/array/struct type-names and brace initializers). Those
  forms are covered by the locked `expr+decl:` vectors once the sibling tasks land.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_PEXPR
open C23 C23.TAST C23.Test

def group : Group := { name := "impl-w2-pexpr", cases := cases }
where
  toks (src : String) : CResult (Array Token) := do
    Lex.convertTokens (← Lex.ppTokenize "t.c" src)
  /-- Canonical form of an expression; "ERROR: msg" on failure. -/
  pe (src : String) : String :=
    match toks src >>= Parse.parseExprOnly with
    | .ok e => e.canon
    | .error d => "ERROR: " ++ d.msg
  /-- The expression must fail to parse. -/
  perr (name : String) (src : String) : Case :=
    check name (fun _ => (pe src).startsWith "ERROR:")
  /-- Full pipeline: parse + semantic analysis of a translation unit. -/
  sema (src : String) : CResult (TUnit × Array Diag) := do
    let tu ← Parse.parseTranslationUnit (← toks src)
    Sema.analyze tu
  /-- `src` must analyze without errors. -/
  okSema (src : String) : Bool := (sema src).toBool
  /-- `src` must analyze without errors. -/
  acc (name : String) (src : String) : Case :=
    check name (fun _ => okSema src)
  /-- `src` must be rejected by the semantic analysis. -/
  rejCase (name : String) (src : String) : Case := rej name src
  /-- `src` must be rejected by the semantic analysis. -/
  rej (name : String) (src : String) : Case :=
    check name (fun _ => match sema src with
      | .error _ => true
      | .ok _ => false)
  /-- Strip integer conversions (and no-op casts) from a checked expression. -/
  stripCasts : TExpr → TExpr
    | .mk (.cast .intToInt x) _ _ => stripCasts x
    | .mk (.cast .noop x) _ _ => stripCasts x
    | e => e
  /-- The expression of the first top-level `return` of a checked body. -/
  findReturn : TStmt → Option TExpr
    | .return_ (some e) => some e
    | .compound items =>
        (items.filterMap (fun s => match s with | .return_ (some e) => some e | _ => none)).head?
    | .label _ s => findReturn s
    | _ => none
  retConst (src : String) : CResult Int := do
    let (u, _) ← sema src
    match u.funcs.head? with
    | some f =>
      match findReturn f.body with
      | some e => match (stripCasts e).kind with
        | .intConst v => pure v
        | _ => throw { msg := "return is not an integer constant" }
      | none => throw { msg := "no return statement" }
    | none => throw { msg := "no function" }
  /-- The integer constant of the first `return` of `src`, or `-999999` on failure. -/
  retOf (src : String) : Int := (retConst src).toOption.getD (-999999)
  /-- `src`'s first `return` must be the constant `n`. -/
  eqNat (name : String) (actual : Unit → Int) (expected : Int) : Case :=
    eq name actual expected
  cases : List Case := [
    --! ### casts (type-name via hooks; basic specifier-only type-names)
    eqStr "cast simple" (fun _ => pe "(int)x") "((int)x)",
    eqStr "cast nested" (fun _ => pe "(int)(long)x") "((int)((long)x))",
    eqStr "cast of unary minus" (fun _ => pe "(unsigned)-1") "((unsigned)(-1))",
    eqStr "cast operand takes postfix ops" (fun _ => pe "(int)x.y") "((int)x.y)",
    eqStr "cast operand takes unary op" (fun _ => pe "(int)*p") "((int)(*p))",
    eqStr "cast binds tighter than binary" (fun _ => pe "(int)a+b") "(((int)a) + b)",
    eqStr "cast of parenthesised" (fun _ => pe "(char)(a+b)") "((char)(a + b))",
    perr "cast without operand rejected" "(int)",

    --! ### sizeof / alignof
    eqStr "sizeof type" (fun _ => pe "sizeof(int)") "sizeof(int)",
    eqStr "sizeof expression" (fun _ => pe "sizeof x") "sizeof(x)",
    eqStr "sizeof parenthesised expression" (fun _ => pe "sizeof(x)") "sizeof(x)",
    eqStr "sizeof binds to unary operand" (fun _ => pe "sizeof x * 2") "(sizeof(x) * 2)",
    eqStr "sizeof of cast expression" (fun _ => pe "sizeof((int)x)") "sizeof(((int)x))",
    perr "sizeof type followed by operand rejected" "sizeof(int)x",
    eqStr "alignof type" (fun _ => pe "alignof(int)") "alignof(int)",
    eqStr "alignof alternate spelling" (fun _ => pe "_Alignof(int)") "alignof(int)",

    --! ### _Generic
    eqStr "generic default" (fun _ => pe "_Generic(x, int: 1, default: 0)") "_Generic(x, int: 1, default: 0)",
    eqStr "generic multiple" (fun _ => pe "_Generic(x, int: 1, char: 2, default: 3)")
      "_Generic(x, int: 1, char: 2, default: 3)",
    eqStr "generic nested in conditional" (fun _ => pe "c ? _Generic(x, int: 1, default: 0) : 2")
      "(c ? _Generic(x, int: 1, default: 0) : 2)",

    --! ### builtins
    eqStr "va_arg builtin" (fun _ => pe "__builtin_va_arg(ap, int)") "__builtin_va_arg(ap, int)",
    eqStr "va_arg builtin in call" (fun _ => pe "f(__builtin_va_arg(ap, long))")
      "f(__builtin_va_arg(ap, long))",
    eqStr "offsetof builtin path" (fun _ => pe "__builtin_offsetof(int, a.b[2].c)")
      "__builtin_offsetof(int, ...)",
    perr "offsetof without designator rejected" "__builtin_offsetof(int)",

    --! ### precedence / associativity corners
    eqStr "conditional right assoc" (fun _ => pe "a?b:c?d:e") "(a ? b : (c ? d : e))",
    eqStr "conditional then-branch takes comma" (fun _ => pe "a?(1,2):3") "(a ? (1 , 2) : 3)",
    eqStr "assignment in conditional else" (fun _ => pe "a?b:c=d") "((a ? b : c) = d)",
    eqStr "compound assign chain" (fun _ => pe "a+=b-=c") "(a += (b -= c))",
    eqStr "pre and post increment" (fun _ => pe "++i + i++") "((++i) + (i++))",
    eqStr "postfix chain" (fun _ => pe "f(1)[2].g(3)") "f(1)[2].g(3)",
    eqStr "deref call" (fun _ => pe "(*f)(1, 2)") "(*f)(1, 2)",
    eqStr "arrow chain with index" (fun _ => pe "p->a->b[0]") "p->a->b[0]",
    eqStr "comma of assignments" (fun _ => pe "a=1, b=2") "((a = 1) , (b = 2))",
    perr "dangling binary operator rejected" "a+",
    perr "empty association list rejected" "_Generic(x)",

    --! ### GNU statement expressions (PH2-GNU)
    eqStr "stmt expr empty" (fun _ => pe "({})") "({...})",
    eqStr "stmt expr simple" (fun _ => pe "({ x; })") "({...})",
    eqStr "stmt expr with declarations" (fun _ => pe "({ int a = 1; a + 1; })") "({...})",
    eqStr "stmt expr as call argument" (fun _ => pe "f(({ x; }), y)") "f(({...}), y)",
    eqStr "stmt expr nested" (fun _ => pe "({ ({ x; }); })") "({...})",
    eqStr "stmt expr in binary" (fun _ => pe "1 + ({ x; })") "(1 + ({...}))",
    perr "unterminated stmt expr rejected" "({ x;",

    --! ### GNU __alignof__ on an expression (PH2-GNU)
    eqStr "alignof expr parenthesised" (fun _ => pe "__alignof__(x)") "alignof(x)",
    eqStr "alignof expr bare operand" (fun _ => pe "__alignof__ x") "alignof(x)",
    eqStr "alignof expr of member" (fun _ => pe "__alignof__(s.f)") "alignof(s.f)",
    eqStr "alignof expr of deref" (fun _ => pe "__alignof__(*p)") "alignof((*p))",
    eqStr "alignof expr binds like sizeof" (fun _ => pe "__alignof__ x + 1") "(alignof(x) + 1)",

    --! ### GNU expression builtins: dedicated AST nodes (FIX-P2-MAN21)
    eqStr "types_compatible_p node" (fun _ => pe "__builtin_types_compatible_p(int, long)")
      "__builtin_types_compatible_p(int, long)",
    eqStr "types_compatible_p in call" (fun _ => pe "f(__builtin_types_compatible_p(char, int))")
      "f(__builtin_types_compatible_p(char, int))",
    eqStr "choose_expr node" (fun _ => pe "__builtin_choose_expr(c, a, b)") "__builtin_choose_expr(c, a, b)",
    eqStr "choose_expr nested" (fun _ => pe "__builtin_choose_expr(c, a, __builtin_choose_expr(d, e, f))")
      "__builtin_choose_expr(c, a, __builtin_choose_expr(d, e, f))",

    --! ### GNU: sema of statement expressions
    acc "stmt expr value in initializer" "int f(void) { int m = ({ int a = 1; a + 1; }); return m; }",
    acc "stmt expr as statement" "int f(void) { ({ ; }); return 0; }",
    acc "stmt expr with loop" "int f(void) { int s = ({ int i; int t = 0; for (i = 0; i < 4; i = i + 1) t = t + i; t; }); return s; }",
    acc "stmt expr with break" "int f(void) { int n = ({ int i = 0; while (1) { i = i + 1; if (i > 3) break; } i; }); return n; }",
    acc "stmt expr with continue" "int f(int x) { int t = 0; for (int i = 0; i < 4; i = i + 1) { int r = ({ if (i == 1) continue; i; }); t = t + r; } return t; }",
    acc "stmt expr with goto out" "int f(void) { int v = ({ goto done; 0; }); done: return v; }",
    acc "stmt expr struct value" "struct S { int a; }; int f(void) { struct S s = ({ struct S t; t.a = 1; t; }); return s.a; }",
    acc "stmt expr nested value" "int f(void) { return ({ int a = ({ 5; }); a; }); }",
    acc "stmt expr shadowing" "int f(void) { int x = 1; int y = ({ int x = 2; x; }); return x + y; }",
    rej "stmt expr at file scope" "int g = ({ 1; });",
    rej "stmt expr void value used" "int f(void) { int m = ({ ; }); return m; }",
    rej "stmt expr undeclared inside" "int f(void) { return ({ zz; }); }",

    --! ### GNU: sema of __alignof__ on an expression
    eqNat "alignof expr of object" (fun _ => retOf "int f(void) { int x; return __alignof__(x); }") 4,
    eqNat "alignof expr of _Alignas object" (fun _ => retOf "int f(void) { _Alignas(16) char b; return __alignof__(b); }") 16,
    eqNat "alignof expr of type differs" (fun _ => retOf "int f(void) { _Alignas(16) char b; return _Alignof(char); }") 1,
    eqNat "alignof expr of double" (fun _ => retOf "int f(void) { return __alignof__(1.0); }") 8,
    rej "alignof expr undeclared" "int f(void) { return __alignof__(zz); }",

    --! ### GNU: sema of the expression builtins
    acc "types_compatible_p same" "int f(void) { return __builtin_types_compatible_p(int, int); }",
    acc "types_compatible_p typedef" "typedef int myint; int f(void) { return __builtin_types_compatible_p(myint, int); }",
    acc "types_compatible_p pointer" "int f(void) { return __builtin_types_compatible_p(int *, int *); }",
    acc "choose expr int" "int f(int c) { return __builtin_choose_expr(1, 1, 2); }",
    acc "choose expr pointers" "int f(int x) { int *p = __builtin_choose_expr(1, &x, (int *)0); return *p; }"
  ]

end Tests.Unit.Impl.W2_PEXPR
