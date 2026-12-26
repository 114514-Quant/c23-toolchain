/-
  Tests.Unit.Impl.W2_SEXPR — implementer-owned unit tests of task W2-SEXPR (group "impl-w2-sexpr").
  End-to-end tests of expression checking (C23/Sema/Expr.lean) through the real
  preprocess → lex → parse → sema pipeline: §6.4.4.1 constant types, string literal objects,
  operator result types (observed via `_Generic`/`sizeof`/`static_assert`), lvalues and
  assignment, calls with argument conversion, member access (anonymous members, bit-fields),
  compound literals, `_Generic`, conditional, `__builtin_offsetof` and the `__builtin_*` calls,
  plus the required diagnostics. Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SEXPR
open C23 C23.Test

/-- Run `src` through preprocess → lex → parse → sema.
    "OK" on success, "ERROR: <message>" on the first diagnostic. -/
private def sema (src : String) : IO String := do
  let r ← PP.preprocess {} (PP.FileSys.ofList [("t.c", src)]) "t.c" src
  match r with
  | .error d => return s!"ERROR: {d.msg}"
  | .ok toks =>
    match Lex.convertTokens toks with
    | .error d => return s!"ERROR: {d.msg}"
    | .ok ts =>
      match Parse.parseTranslationUnit ts with
      | .error d => return s!"ERROR: {d.msg}"
      | .ok ast =>
        match Sema.analyze ast with
        | .error d => return s!"ERROR: {d.msg}"
        | .ok _ => return "OK"

/-- The source must sema-check cleanly. -/
private def ok (name : String) (src : String) : Case :=
  checkIO name (do
    let r ← sema src
    return if r == "OK" then none else some s!"expected success, got «{r}»")

/-- The source must fail with a diagnostic containing `part`. -/
private def bad (name : String) (src : String) (part : String) : Case :=
  checkIO name (do
    let r ← sema src
    if !r.startsWith "ERROR:" then return some s!"expected an error, got «{r}»"
    else if (r.splitOn part).length ≤ 1 then
      return some s!"expected error containing «{part}», got «{r}»"
    else return none)

/-- `int main(void) { BODY }` must check cleanly. -/
private def fnOk (name : String) (body : String) : Case :=
  ok name ("int main(void) { " ++ body ++ " }")

private def fnBad (name : String) (body : String) (part : String) : Case :=
  bad name ("int main(void) { " ++ body ++ " }") part

def cases : List Case := [
  -- §6.4.4.1: type of integer constants
  ok "sexpr: decimal int" "static_assert(_Generic(1, int: 1, default: 0));",
  ok "sexpr: decimal over int is long" "static_assert(_Generic(2147483648, long: 1, default: 0));",
  ok "sexpr: hex may pick unsigned" "static_assert(_Generic(0xffffffff, unsigned int: 1, default: 0));",
  ok "sexpr: u suffix" "static_assert(_Generic(1u, unsigned int: 1, default: 0));",
  ok "sexpr: L suffix" "static_assert(_Generic(1L, long: 1, default: 0));",
  ok "sexpr: LL suffix" "static_assert(_Generic(1LL, long long: 1, default: 0));",
  -- other constants (§6.4.4)
  ok "sexpr: char constant is int" "static_assert(_Generic('a', int: 1, default: 0));",
  ok "sexpr: true is bool" "static_assert(_Generic(true, bool: 1, default: 0));",
  ok "sexpr: nullptr_t" "static_assert(_Generic(nullptr, typeof(nullptr): 1, default: 0));",
  ok "sexpr: floating suffixes"
    "static_assert(_Generic(1.0, double: 1, default: 0)); static_assert(_Generic(1.0f, float: 1, default: 0)); static_assert(_Generic(1.0L, long double: 1, default: 0));",
  -- usual arithmetic conversions (§6.3.1.8) and promotions
  ok "sexpr: uac int+unsigned" "static_assert(_Generic(1 + 1u, unsigned int: 1, default: 0));",
  ok "sexpr: uac long+int" "static_assert(_Generic(1L + 2, long: 1, default: 0));",
  ok "sexpr: uac int+double" "static_assert(_Generic(1 + 2.0, double: 1, default: 0));",
  ok "sexpr: char promotes to int" "static_assert(_Generic((char)1 + (char)1, int: 1, default: 0));",
  -- unary operators (§6.5.3)
  ok "sexpr: unary minus type" "static_assert(_Generic(-1, int: 1, default: 0));",
  ok "sexpr: unary minus unsigned" "static_assert(_Generic(-1u, unsigned int: 1, default: 0));",
  ok "sexpr: complement" "static_assert(_Generic(~0, int: 1, default: 0));",
  ok "sexpr: logical not is int" "static_assert(_Generic(!0, int: 1, default: 0));",
  -- sizeof / _Alignof (§6.5.3.4)
  ok "sexpr: sizeof basics"
    "static_assert(sizeof(int) == 4 && sizeof(char) == 1 && sizeof(long) == 8 && sizeof(double) == 8);",
  ok "sexpr: sizeof char constant" "static_assert(sizeof('a') == 4);",
  ok "sexpr: sizeof pointer" "static_assert(sizeof(int*) == 8 && sizeof(char*) == 8);",
  ok "sexpr: alignof" "static_assert(_Alignof(int) == 4 && _Alignof(double) == 8);",
  -- string literals (§6.4.5): static array object with terminating zero
  ok "sexpr: string literal object" "static_assert(sizeof(\"abc\") == 4);",
  ok "sexpr: string decay" "static_assert(_Generic(\"abc\", char*: 1, default: 0));",
  -- conditional operator (§6.5.15)
  ok "sexpr: conditional uac" "static_assert(_Generic(1 ? 2 : 3u, unsigned int: 1, default: 0));",
  ok "sexpr: conditional pointer vs void*"
    "int main(void) { int *p; return _Generic(1 ? p : (void*)0, void*: 1, default: 0); }",
  -- _Generic (§6.5.1.1)
  ok "sexpr: generic default" "static_assert(_Generic(1.0, int: 0, default: 1));",
  bad "sexpr: generic two matches" "static_assert(_Generic(1, int: 1, int: 2));"
    "more than one matching type",
  bad "sexpr: generic no match" "static_assert(_Generic(1, double: 1));"
    "no matching association",
  -- integer constant expressions fold (§6.6)
  ok "sexpr: const expr folding" "static_assert(1 + 2 * 3 == 7);",
  fnOk "sexpr: const expr in array size" "int a[2 + 3]; return a[0];",
  -- assignment (§6.5.16)
  fnOk "sexpr: simple assignment" "int x; x = 5; return x;",
  fnOk "sexpr: assignment converts" "int x; x = 2.5; double d; d = 1; return x + (int)d;",
  fnOk "sexpr: compound assign arith" "int x = 1; x += 2; x *= 3; x <<= 1; x -= 1; return x;",
  fnOk "sexpr: compound assign pointer" "int a[4]; int *p = a; p += 2; p -= 1; return *p;",
  fnBad "sexpr: assign to rvalue" "1 = 2;" "not assignable",
  fnBad "sexpr: assign to array" "int a[2]; a = 0;" "not assignable",
  -- ++ / -- (§6.5.2.4)
  fnOk "sexpr: incdec" "int x = 0; x++; ++x; x--; --x; return x;",
  fnOk "sexpr: pointer incdec" "int a[2]; int *p = a; p++; return *p;",
  fnBad "sexpr: incdec rvalue" "1++;" "lvalue required",
  -- & and * (§6.5.3.2)
  fnOk "sexpr: addr and deref" "int x = 1; int *p = &x; return *p;",
  fnBad "sexpr: addr of rvalue" "int *p = &1;" "cannot take the address",
  fnBad "sexpr: deref non-pointer" "int x = 1; return *x;" "cannot dereference",
  -- subscript (§6.5.2.1)
  fnOk "sexpr: subscript" "int a[3]; a[0] = 1; a[2] = 3; return a[0] + a[2];",
  fnBad "sexpr: subscript non-pointer" "int x; return x[0];" "subscripted value",
  -- calls (§6.5.2.2)
  ok "sexpr: call with prototype" "int f(int a, int b); int main(void) { return f(1, 2); }",
  bad "sexpr: call wrong arg count" "int f(int); int main(void) { return f(1, 2); }"
    "wrong number of arguments",
  ok "sexpr: variadic call default promotions"
    "int g(int, ...); int main(void) { return g(1, 2, 3.0f, (char)1); }",
  ok "sexpr: function pointer call" "int f(int); int main(void) { int (*fp)(int) = f; return fp(1); }",
  fnBad "sexpr: call non-function" "int x; return x(1);" "not a function",
  -- member access (§6.5.2.3), incl. anonymous members and bit-fields
  ok "sexpr: member access"
    "struct S { int a; double b; }; int main(void) { struct S s; s.a = 1; s.b = 2.0; return s.a; }",
  ok "sexpr: arrow access"
    "struct S { int a; }; int main(void) { struct S s; struct S *p = &s; p->a = 1; return p->a; }",
  ok "sexpr: anonymous member"
    "struct T { struct { int x; }; int y; }; int main(void) { struct T t; t.x = 1; return t.x + t.y; }",
  ok "sexpr: bitfield member"
    "struct B { unsigned f : 3; }; int main(void) { struct B b; b.f = 5; return b.f; }",
  bad "sexpr: no such member" "struct S { int a; }; int main(void) { struct S s; return s.b; }"
    "no member named",
  fnBad "sexpr: member on non-record" "int x; return x.y;" "non-record",
  -- __builtin_offsetof
  ok "sexpr: offsetof" "struct S { char a; int b; }; static_assert(__builtin_offsetof(struct S, b) == 4);",
  -- compound literals (§6.5.2.5)
  fnOk "sexpr: compound literal scalar" "int x = (int){5}; return x;",
  ok "sexpr: compound literal struct"
    "struct P { int x; int y; }; int main(void) { struct P p; p = (struct P){1, 2}; return p.x + p.y; }",
  -- __builtin_* calls
  fnOk "sexpr: builtin expect" "return __builtin_expect(1, 1);",
  fnOk "sexpr: builtin popcount" "return __builtin_popcount(7u);",
  fnBad "sexpr: unknown builtin" "return __builtin_nonsense(1);" "unknown builtin",
  -- varargs (§7.16.1): va_list object, va_start/va_arg/va_end
  ok "sexpr: va_list machinery"
    "int f(int n, ...) { __builtin_va_list ap; __builtin_va_start(ap, n); int x = __builtin_va_arg(ap, int); __builtin_va_end(ap); return x; } int main(void) { return f(1, 2); }",
  -- diagnostics for bad identifiers
  fnBad "sexpr: undeclared identifier" "return nope;" "use of undeclared identifier",
]

def group : Group := { name := "impl-w2-sexpr", cases := cases }

end Tests.Unit.Impl.W2_SEXPR
