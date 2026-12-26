/-
  Tests.Unit.Impl.W2_LBUILTIN — implementer-owned unit tests of task W2-LBUILTIN (group
  "impl-w2-lbuiltin").

  Tests of builtin lowering through the real pipeline (parse → sema → lower with the real
  `C23.IR.LowerExpr`/`LowerStmt`/`Builtins` → IR interpreter): `va_start`/`va_arg`/`va_copy`/
  `va_end` (ints, floats, chars, pointers, aggregates, forwarding through helper functions),
  and `__builtin_alloca`, `__builtin_bswap*`, `__builtin_clz/ctz/popcount`,
  `__builtin_{add,sub,mul}_overflow` (exact mathematical result, all widths and signedness
  combinations), plus `__builtin_trap`/`__builtin_unreachable` behaviour.
-/

import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_LBUILTIN
open C23
open C23.IR
open C23.TAST
open C23.Test

/-- Hooks wiring the REAL lowering (`LowerExpr` + `LowerStmt` + `Builtins`). -/
def mkRealHooks : Nat → LowerHooks
  | 0 => LowerHooks.exhausted
  | n + 1 =>
    let h := mkRealHooks n
    { expr := lowerExpr h
      addr := lowerAddr h
      cond := lowerCond h
      stmt := lowerStmt h
      init := lowerInit h
      builtin := lowerBuiltin h }

/-- Lower a translation unit with the real lowering. -/
def lowerRealTU (tu : TUnit) : CResult Module := do
  let h := mkRealHooks 2000
  let mut funcs : Array Func := #[]
  for f in tu.funcs do
    funcs := funcs.push (← lowerFunction h tu.tags f)
  return { globals := tu.globals.toArray.map (lowerGlobal tu.tags)
           funcs := funcs, externs := tu.externs }

/-- Parse + semantic analysis of `src`. -/
def sema (src : String) : CResult TUnit := do
  let toks ← Lex.convertTokens (← Lex.ppTokenize "t.c" src)
  let tu ← Parse.parseTranslationUnit toks
  match Sema.analyze tu with
  | .error d => .error d
  | .ok (tu2, _) => .ok tu2

/-- Full pipeline: parse, analyze, lower, run in the IR interpreter. -/
def runSrc (src : String) : Except String (Int × String) :=
  match sema src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok tu =>
    match lowerRealTU tu with
    | .error d => .error s!"lower: {d.msg}"
    | .ok m =>
      match interpMain m 100000 with
      | .ok r => .ok (r.exitCode, r.stdout)
      | .error e => .error e

/-- The program must run and exit with `code`. -/
def exitCase (name : String) (src : String) (code : Int) : Case :=
  eq name (fun _ => match runSrc src with | .ok (c, _) => some c | .error _ => none) (some code)

/-- The program must fail (rejected by sema, lowering or the interpreter). -/
def runFailCase (name : String) (src : String) : Case :=
  check name (fun _ => match runSrc src with | .error _ => true | .ok _ => false)
    "expected the program to fail"

/-! ## va_start / va_arg / va_copy / va_end -/

def cases : List Case := [
    --! integer arguments through the register save area
    exitCase "va int sum" "
    static int vsum(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      int s = 0;
      for (int i = 0; i < n; i++) s += __builtin_va_arg(ap, int);
      __builtin_va_end(ap);
      return s;
    }
    int main(void) { return vsum(4, 1, 2, 3, 3 + 1) == 10 ? 5 : 1; }" 5,
    --! double arguments
    exitCase "va double sum" "
    static double dsum(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      double s = 0.0;
      for (int i = 0; i < n; i++) s += __builtin_va_arg(ap, double);
      __builtin_va_end(ap);
      return s;
    }
    int main(void) { return dsum(3, 1.5, 2.5, 3.0) == 7.0 ? 7 : 1; }" 7,
    --! alternating integer/float arguments consume the right slots
    exitCase "va mixed int and double" "
    static double mix(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      double s = 0.0;
      for (int i = 0; i < n; i++) s += __builtin_va_arg(ap, int) + __builtin_va_arg(ap, double);
      __builtin_va_end(ap);
      return s;
    }
    int main(void) { return mix(2, 10, 2.5, 20, 3.5) == 36.0 ? 3 : 1; }" 3,
    --! char arguments are promoted; va_arg reads the promoted slot
    exitCase "va char args" "
    static int va_arg_char(__builtin_va_list *ap) { return __builtin_va_arg(*ap, char); }
    static int csum(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      int s = 0;
      for (int i = 0; i < n; i++) s += va_arg_char(&ap);
      __builtin_va_end(ap);
      return s;
    }
    int main(void) { return csum(3, 'a', 'b', 'c') == 294 ? 4 : 1; }" 4,
    --! pointer arguments
    exitCase "va pointer args" "
    static void settwo(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      int *p = __builtin_va_arg(ap, int *);
      int *q = __builtin_va_arg(ap, int *);
      __builtin_va_end(ap);
      *p = 11;
      *q = 22;
    }
    int main(void) { int a, b; settwo(2, &a, &b); return a * 100 + b; }" 1122,
    --! va forwarding through a helper taking a va_list pointer
    exitCase "va list forward" "
    static int consume(int n, __builtin_va_list *ap) {
      int s = 0;
      for (int i = 0; i < n; i++) s += __builtin_va_arg(*ap, int);
      return s;
    }
    static int vsum(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      int s = consume(n, &ap);
      __builtin_va_end(ap);
      return s;
    }
    int main(void) { return vsum(3, 7, 8, 9) == 24 ? 9 : 1; }" 9,
    --! va_copy: the copy restarts consumption
    exitCase "va copy restart" "
    static int f(int n, ...) {
      __builtin_va_list ap, cp;
      __builtin_va_start(ap, n);
      __builtin_va_copy(cp, ap);
      int a = __builtin_va_arg(ap, int);
      int b = __builtin_va_arg(cp, int);
      int c = __builtin_va_arg(cp, int);
      __builtin_va_end(ap);
      __builtin_va_end(cp);
      return a * 100 + b * 10 + c;
    }
    int main(void) { return f(3, 5, 6, 7) == 556 ? 8 : 1; }" 8,
    --! aggregate arguments
    exitCase "va struct arg" "
    struct P { int x; int y; };
    static int f(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      struct P p;
      p = __builtin_va_arg(ap, struct P);
      __builtin_va_end(ap);
      return p.x + p.y * 10;
    }
    int main(void) { struct P q = {3, 4}; return f(1, q) == 43 ? 8 : 1; }" 8,
    --! more than six integer arguments spill to the overflow area
    exitCase "va stack ints" "
    static int vsum(int n, ...) {
      __builtin_va_list ap;
      __builtin_va_start(ap, n);
      int s = 0;
      for (int i = 0; i < n; i++) s += __builtin_va_arg(ap, int);
      __builtin_va_end(ap);
      return s;
    }
    int main(void) { return vsum(9, 1, 2, 3, 4, 5, 6, 7, 8, 9) == 45 ? 11 : 1; }" 11,

    --! __builtin_alloca
    exitCase "alloca basic" "
    int main(void) {
      int *p = __builtin_alloca(3 * sizeof(int));
      p[0] = 1; p[1] = 2; p[2] = 3;
      return p[0] + p[1] + p[2];
    }" 6,
    exitCase "alloca in loop" "
    int main(void) {
      int s = 0;
      for (int i = 0; i < 3; i++) {
        int *p = __builtin_alloca(4 * sizeof(int));
        for (int j = 0; j < 4; j++) p[j] = i + j;
        s += p[0] + p[1] + p[2] + p[3];
      }
      return s;
    }" 30,
    exitCase "alloca with struct" "
    struct P { int x; int y; };
    int main(void) {
      struct P *p = __builtin_alloca(sizeof(struct P) * 2);
      p[0].x = 1; p[0].y = 2; p[1].x = 3; p[1].y = 4;
      return (p[0].x + p[0].y) * 10 + (p[1].x + p[1].y);
    }" 37,

    --! __builtin_bswap*
    exitCase "bswap16" "int main(void) { return __builtin_bswap16(0x1234) == 0x3412 ? 6 : 1; }" 6,
    exitCase "bswap32" "int main(void) { return __builtin_bswap32(0x12345678u) == 0x78563412u ? 7 : 1; }" 7,
    exitCase "bswap64" "
    int main(void) {
      unsigned long long r = __builtin_bswap64(0x0123456789ABCDEFull);
      return (r >> 32) == 0xEFCDAB89ull && (r & 0xFFFFFFFFull) == 0x67452301ull ? 8 : 1;
    }" 8,

    --! __builtin_popcount / clz / ctz
    exitCase "popcount" "
    int main(void) {
      if (__builtin_popcount(0xFu) != 4) return 1;
      if (__builtin_popcount(0xFFFFFFFFu) != 32) return 2;
      unsigned long long big = 0x7FFFFFFFFFFFFFFFull;
      if (__builtin_popcountll(big) != 63) return 3;
      if (__builtin_popcount(0u) != 0) return 4;
      if (__builtin_popcount(0x100000001ul) != 1) return 5;
      if (__builtin_popcountl(0x100000001ul) != 2) return 6;
      return 12;
    }" 12,
    exitCase "clz ctz" "
    int main(void) {
      if (__builtin_clz(1u) != 31) return 1;
      if (__builtin_ctz(8u) != 3) return 2;
      if (__builtin_clzl(1ul) != 63) return 3;
      if (__builtin_ctzll(1ul << 63) != 63) return 4;
      if (__builtin_clz(0x80000000u) != 0) return 5;
      if (__builtin_ctz(0x10u) != 4) return 6;
      if (__builtin_clz(1ul) != 31) return 7;
      if (__builtin_clzl(0x100000001ul) != 31) return 8;
      return 12;
    }" 12,
    exitCase "parity" "
    int main(void) {
      if (__builtin_parity(0x7u) != 1) return 1;
      if (__builtin_parity(0x100000001ul) != 1) return 2;
      if (__builtin_parityl(0x100000001ul) != 0) return 3;
      return 12;
    }" 12,
    exitCase "bit builtins volatile" "
    int main(void) {
      volatile unsigned int vu = 0xFu;
      volatile unsigned long vl = 0x100000001ul;
      if (__builtin_popcount(vu) != 4) return 1;
      if (__builtin_clz(vu) != 28) return 2;
      if (__builtin_ctz(vu) != 0) return 3;
      if (__builtin_popcountl(vl) != 2) return 4;
      if (__builtin_parity(vl) != 1) return 5;
      if (__builtin_ffs(-3) != 1) return 6;
      return 12;
    }" 12,

    --! __builtin_{add,sub,mul}_overflow
    exitCase "add overflow ok" "
    int main(void) {
      int r;
      if (__builtin_add_overflow(1, 2, &r)) return 1;
      return r == 3 ? 14 : 2;
    }" 14,
    exitCase "add overflow signed wrap" "
    int main(void) {
      int r;
      if (__builtin_add_overflow(0x7FFFFFFF, 1, &r))
        return r == (-0x7FFFFFFF - 1) ? 13 : 14;
      return 15;
    }" 13,
    exitCase "add overflow unsigned wrap" "
    int main(void) {
      unsigned r;
      if (__builtin_add_overflow(0xFFFFFFFFu, 1u, &r))
        return r == 0u ? 16 : 17;
      return 18;
    }" 16,
    exitCase "sub overflow signed" "
    int main(void) {
      int r;
      if (__builtin_sub_overflow(-0x7FFFFFFF - 1, 1, &r))
        return r == 0x7FFFFFFF ? 19 : 20;
      return 21;
    }" 19,
    exitCase "mul overflow ok" "
    int main(void) {
      long r;
      if (__builtin_mul_overflow(1000000L, 1000L, &r)) return 1;
      return 22;
    }" 22,
    exitCase "mul overflow wrap" "
    int main(void) {
      int r;
      if (__builtin_mul_overflow(100000, 100000, &r))
        return r == 1410065408 ? 24 : 25;
      return 26;
    }" 24,
    exitCase "mul overflow long long edge" "
    int main(void) {
      long long r;
      if (__builtin_mul_overflow(-9223372036854775807L - 1, -1L, &r)) return 27;
      return 28;
    }" 27,
    exitCase "overflow narrow result type" "
    int main(void) {
      char r;
      if (__builtin_add_overflow(100, 100, &r)) return r == -56 ? 29 : 30;
      return 31;
    }" 29,
    exitCase "overflow unsigned char fits" "
    int main(void) {
      unsigned char r;
      if (__builtin_add_overflow(200, 50, &r)) return 1;
      return r == 250 ? 30 : 31;
    }" 30,

    runFailCase "trap aborts" "int main(void) { __builtin_trap(); return 0; }",
    exitCase "unreachable not taken" "
    int main(void) {
      int x = 0;
      if (x) __builtin_unreachable();
      return 15;
    }" 15,
    exitCase "expect passes value through" "
    int main(void) {
      int x = 3;
      if (__builtin_expect(x, 0) != 3) return 1;
      return 16;
    }" 16
]

def group : Group := { name := "impl-w2-lbuiltin", cases := cases }

end Tests.Unit.Impl.W2_LBUILTIN
