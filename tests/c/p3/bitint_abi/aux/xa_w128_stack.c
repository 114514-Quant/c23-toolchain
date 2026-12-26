/* clang-compiled callee for xi_w128_stack: the 1-GP-register-left fallback for
 * _BitInt(128) - five ints leave r9 only, so the 16-byte argument travels on
 * the stack while the trailing int takes r9.  Also a dirty-padding checker:
 * the caller may hand us a value whose bits above N-1 are not the canonical
 * sign extension; the value itself (bits 0..N-1) must still compare correctly. */
typedef unsigned _BitInt(128) u128;
typedef _BitInt(128) b128;
typedef _BitInt(100) b100;

extern int seen_args, seen_lo, seen_hi, seen_last;   /* defined in the caller */

void w128stack_f(int a1, int a2, int a3, int a4, int a5, b128 w, int last) {
  u128 u = (u128)w;
  seen_args = a1 == 11 && a2 == 22 && a3 == 33 && a4 == 44 && a5 == 55;
  seen_lo = (unsigned long)u == 0x123456789abcdef0UL;
  seen_hi = (unsigned long)(u >> 64) == 0x0fedcba987654321UL;
  seen_last = last == 66;
}

/* dirty-padding checkers: the caller hands us _BitInt(100) values whose bits
 * above 99 are not the canonical sign extension; only bits 0..99 count. */
int w128dirty0(b100 v) { return v == 0; }
int w128dirtym1(b100 v) { return v == (b100)-1; }
