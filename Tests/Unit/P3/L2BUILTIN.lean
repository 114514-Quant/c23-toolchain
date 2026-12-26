/-
  Tests.Unit.P3.L2BUILTIN — unit tests of task PH3-L2-BUILTINS (GNU bit-count / frame / prefetch
  builtins) (group "p3-l2builtin", ELEC-500): the 15 bit-count builtins (`__builtin_clz/ctz/
  popcount/parity/ffs` with `l`/`ll` suffixes, signed arguments converting implicitly to the
  parameter type) and `__builtin_prefetch` run through the real front end — parse → Sema →
  IR lowering → interpreter. `__builtin_frame_address`/`__builtin_return_address` are not
  supported by the interpreter, so those cases check Sema acceptance/rejection and the lowered
  IR shape instead.
  Case names must start with the prefix "p3-l2builtin:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit
import C23.IR.Interp

namespace C23.IR

/-- Is there an instruction of the module matching `p`? -/
def Module.hasInst (m : Module) (p : Inst → Bool) : Bool :=
  m.funcs.any (fun f => f.blocks.any (fun b => b.insts.any p))

end C23.IR

namespace Tests.Unit.P3.L2BUILTIN
open C23 C23.IR C23.TAST C23.Test

/-! ### Source → IR → interpreter pipeline -/

/-- Parse + semantic analysis of `src`. -/
def sema (src : String) : CResult TUnit := do
  let toks ← Lex.convertTokens (← Lex.ppTokenize "t.c" src)
  let tu ← Parse.parseTranslationUnit toks
  (Sema.analyze tu).map (·.1)

/-- Lower a sema'd unit to IR (the real lowering incl. `C23.IR.Builtins`). -/
def lower (tu : TUnit) : CResult Module := IR.lowerTUWith tu {}

/-- Full pipeline: parse, analyze, lower, run in the IR interpreter. -/
def runSrc (src : String) : Except String (Int × String) :=
  match sema src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok tu =>
    match lower tu with
    | .error d => .error d.msg
    | .ok m =>
      match interpMain m 100000 with
      | .error e => .error e
      | .ok r => .ok (r.exitCode, r.stdout)

/-- The program must run and exit with `code`. -/
def exitCase (name : String) (src : String) (code : Int) : Case :=
  eq name (fun _ => match runSrc src with | .ok (c, _) => some c | .error _ => none) (some code)

/-- The program must run, exit with `code` and print exactly `out`. -/
def outCase (name : String) (src : String) (code : Int) (out : String) : Case :=
  eq name (fun _ => match runSrc src with | .ok r => some r | .error _ => none)
    (some (code, out))

/-- The program must be rejected (sema, lowering or interpreter). -/
def runFailCase (name : String) (src : String) : Case :=
  { name := name, run := fun _ =>
    pure (match runSrc src with | .error _ => none | .ok _ => some "expected failure") }

/-- Sema must accept the program (used for frame/return addresses, which the interpreter
    cannot run). -/
def semaOKCase (name : String) (src : String) : Case :=
  check name (fun _ => match sema src with | .ok _ => true | .error _ => false)
    "sema rejected the program"

/-- The lowered IR must contain a `frameAddr` / `retAddr` instruction. -/
def frameInstCase (name : String) (src : String) (ret : Bool) : Case :=
  check name (fun _ =>
    match sema src with
    | .error _ => false
    | .ok tu =>
      match lower tu with
      | .error _ => false
      | .ok m => m.hasInst (fun i => if ret then i matches .retAddr _ _ else i matches .frameAddr _ _))
    "expected the builtin in the lowered IR"

/-! ### Bit-count builtins on `unsigned int` -/

def cases : List Case := [
  outCase "clz ctz popcount parity uint" "
    int main(void) {
      if (__builtin_clz(1) != 31) return 1;
      if (__builtin_clz(0x80000000u) != 0) return 2;
      if (__builtin_ctz(0x10) != 4) return 3;
      if (__builtin_ctz(1) != 0) return 4;
      if (__builtin_popcount(0xff) != 8) return 5;
      if (__builtin_popcount(0x1010) != 2) return 6;
      if (__builtin_parity(7) != 1) return 7;
      if (__builtin_parity(0xf) != 0) return 8;
      return 0;
    }" 0 "",

  exitCase "signed args convert to unsigned" "
    int main(void) {
      if (__builtin_clz(1) != 31) return 1;          /* int literal → unsigned int */
      if (__builtin_ctz(-16) != 4) return 2;         /* -16 → 0xfffffff0 */
      if (__builtin_popcount(-1) != 32) return 3;    /* 0xffffffff */
      if (__builtin_parity(-1) != 0) return 4;
      if (__builtin_clz((-2147483647 - 1)) != 0) return 5;  /* INT_MIN → 0x80000000 */
      return 0;
    }" 0,

  exitCase "clz ctz long long widths" "
    int main(void) {
      if (__builtin_clzl(1UL) != 63) return 1;
      if (__builtin_clzll(1LL << 40) != 23) return 2;
      if (__builtin_ctzl(0x100000000UL) != 32) return 3;
      if (__builtin_ctzll(1LL << 40) != 40) return 4;
      if (__builtin_popcountl(0xfffffffffffffff0UL) != 60) return 5;
      if (__builtin_popcountll(0xffffffffffffffffULL) != 64) return 6;
      if (__builtin_parityl(0xf0f0f0f0f0f0f0f0UL) != 0) return 7;
      if (__builtin_parityll(0x7ULL) != 1) return 8;
      return 0;
    }" 0,

  exitCase "ffs family" "
    int main(void) {
      if (__builtin_ffs(0) != 0) return 1;
      if (__builtin_ffs(1) != 1) return 2;
      if (__builtin_ffs(0x10) != 5) return 3;
      if (__builtin_ffs(-8) != 4) return 4;
      if (__builtin_ffs((-2147483647 - 1)) != 32) return 5;  /* INT_MIN: bit 31 */
      if (__builtin_ffsl(0x100000000L) != 33) return 6;
      if (__builtin_ffsll(1LL << 40) != 41) return 7;
      if (__builtin_ffsll(0x8000000000000000LL) != 64) return 8;
      return 0;
    }" 0,

  exitCase "parity of negative int is even" "
    int main(void) {
      /* sext replicates the sign bit: an even number of extra 1-bits keeps the parity */
      if (__builtin_parity(-1) != 0) return 1;
      if (__builtin_parityl(-2L) != 1) return 2;
      if (__builtin_parityll(-3LL) != 1) return 3;
      return 0;
    }" 0,

  exitCase "prefetch evaluates its argument" "
    int a[4];
    int main(void) {
      int i = 0;
      __builtin_prefetch(a + i++, 0, 1);
      __builtin_prefetch(a + i, 1);
      __builtin_prefetch(a);
      return i * 10;
    }" 10,

  exitCase "prefetch accepts null pointer constant" "
    int main(void) {
      __builtin_prefetch(0);
      __builtin_prefetch(0, 1);
      __builtin_prefetch(0, 0, 3);
      return 0;
    }" 0,

  --! frame/return address: level 0 accepted, returns void * (not runnable in the interpreter)
  semaOKCase "__builtin_frame_address(0)" "
    int main(void) { void *p = __builtin_frame_address(0); return p != 0 ? 0 : 1; }",
  semaOKCase "__builtin_return_address(0)" "
    int main(void) { void *p = __builtin_return_address(0); return p != 0 ? 0 : 1; }",
  runFailCase "frame address negative level" "
    int main(void) { return __builtin_frame_address(-1) != 0 ? 1 : 0; }",
  runFailCase "return address negative level" "
    int main(void) { return __builtin_return_address(-1) != 0 ? 1 : 0; }",
  runFailCase "frame address non-constant level" "
    int main(void) { int l = 0; return __builtin_frame_address(l) != 0 ? 1 : 0; }",
  runFailCase "frame address arity 0" "
    int main(void) { return __builtin_frame_address() != 0 ? 1 : 0; }",
  runFailCase "return address arity 2" "
    int main(void) { return __builtin_return_address(0, 0) != 0 ? 1 : 0; }",
  frameInstCase "frame address lowers to frameAddr" "
    void *f(void) { return __builtin_frame_address(0); }" false,
  frameInstCase "return address lowers to retAddr" "
    void *f(void) { return __builtin_return_address(0); }" true,

  --! prefetch: arity and constant-argument validation
  runFailCase "prefetch arity 0" "
    int a; int main(void) { __builtin_prefetch(); return 0; }",
  runFailCase "prefetch arity 4" "
    int a; int main(void) { __builtin_prefetch(&a, 0, 1, 2); return 0; }",
  runFailCase "prefetch rw 2" "
    int a; int main(void) { __builtin_prefetch(&a, 2); return 0; }",
  runFailCase "prefetch locality 4" "
    int a; int main(void) { __builtin_prefetch(&a, 0, 4); return 0; }",
  runFailCase "prefetch non-constant rw" "
    int a; int main(int argc) { __builtin_prefetch(&a, argc); return 0; }",
  runFailCase "prefetch non-pointer address" "
    int main(void) { __builtin_prefetch(42); return 0; }",
  runFailCase "clz rejects pointer argument" "
    int a; int main(void) { return __builtin_clz(&a); }",
  runFailCase "popcount arity 2" "
    int main(void) { return __builtin_popcount(1, 2); }"
]

def group : Group := { name := "p3-l2builtin", cases := cases }

end Tests.Unit.P3.L2BUILTIN
