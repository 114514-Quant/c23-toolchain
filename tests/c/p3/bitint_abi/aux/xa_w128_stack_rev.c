/* clang-compiled caller for xi_w128_stack_rev: drives c23cc callees.  Builds
 * the distinct low/high limb values for the stack-passed _BitInt(128) and two
 * dirty-padding _BitInt(100) values (bits above 99 not the canonical sign
 * extension); the c23cc checkers must look at bits 0..N-1 only. */
typedef unsigned _BitInt(128) u128;
typedef _BitInt(128) b128;
typedef _BitInt(100) b100;
extern void w128stack_rev_run(void);
extern void w128stack_f(int, int, int, int, int, b128, int);
extern int w128dirty0(b100);
extern int w128dirtym1(b100);
extern int seen_args, seen_lo, seen_hi, seen_last, dirty_ok;

void w128stack_rev_run(void) {
  u128 wu = (u128)0x123456789abcdef0UL | ((u128)0x0fedcba987654321UL << 64);
  w128stack_f(11, 22, 33, 44, 55, (b128)wu, 66);
  /* value 0 with dirty padding: bits 100..127 are ones */
  union { b100 v; unsigned long pat[2]; } z;
  z.pat[0] = 0;
  z.pat[1] = 0xFFFFFFF000000000UL;   /* global bits 100..127 = 1 */
  /* value -1 with dirty padding: bits 100..127 are zero */
  union { b100 v; unsigned long pat[2]; } m;
  m.pat[0] = 0UL - 1;
  m.pat[1] = 0xFFFFFFFFFUL;  /* global bits 64..99 = 1, 100..127 = 0 */
  dirty_ok = 0;
  dirty_ok |= w128dirty0(z.v);
  dirty_ok |= w128dirty0((b100)0) << 1;
  dirty_ok |= (w128dirty0((b100)5) == 0) << 2;
  dirty_ok |= w128dirtym1(m.v) << 3;
  dirty_ok |= (w128dirtym1((b100)-1) == 1) << 4;
  dirty_ok |= (w128dirtym1((b100)5) == 0) << 5;
}
