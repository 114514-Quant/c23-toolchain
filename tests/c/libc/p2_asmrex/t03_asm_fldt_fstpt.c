// t03: top-level __asm__ functions that use %r12-%r15 as base registers for
// fldt/fstpt (10-byte x87 memory forms).  Before the fix these encoded without
// the REX prefix, so (%r15) silently became (%rdi) etc.
#include <stdio.h>
// FEATURES: lang.gnu.asm-basic lang.type.long-double libc.stdio.printf

__asm__(
".text\n"
".globl asmrex_copyld\n"
"asmrex_copyld:\n"          /* void asmrex_copyld(const long double *src, long double *dst) */
"  pushq %r15\n"
"  pushq %r12\n"
"  movq %rdi, %r15\n"
"  movq %rsi, %r12\n"
"  fldt 0(%r15)\n"
"  fstpt 0(%r12)\n"
"  popq %r12\n"
"  popq %r15\n"
"  ret\n"
".globl asmrex_swapld\n"
"asmrex_swapld:\n"          /* void asmrex_swapld(long double *a, long double *b) */
"  pushq %r15\n"
"  pushq %r14\n"
"  pushq %r13\n"
"  pushq %r12\n"
"  movq %rdi, %r15\n"
"  movq %rsi, %r14\n"
"  fldt 0(%r15)\n"
"  fldt 0(%r14)\n"
"  fstpt 0(%r15)\n"
"  fstpt 0(%r14)\n"
"  popq %r12\n"
"  popq %r13\n"
"  popq %r14\n"
"  popq %r15\n"
"  ret\n"
);
void asmrex_copyld(const long double *src, long double *dst);
void asmrex_swapld(long double *a, long double *b);

int main(void) {
  long double a = 3.5L, b = 0;
  long double c = 1.25L, d = 9.0L;
  asmrex_copyld(&a, &b);
  asmrex_swapld(&c, &d);
  printf("%.2Lf %.2Lf %.2Lf %.2Lf\n", a, b, c, d);
  return 0;
}
