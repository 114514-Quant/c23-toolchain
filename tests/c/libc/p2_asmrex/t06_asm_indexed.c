/* t06: x87 memory forms with base+index addressing where both registers are
   r8-r15 (REX.B and REX.X must both be emitted, e.g. `fldt (%r8,%r9,2)`). */
#include <stdio.h>
// FEATURES: lang.gnu.asm-basic lang.type.long-double libc.stdio.printf

__asm__(
".text\n"
".globl asmrex_cpy2\n"
"asmrex_cpy2:\n"            /* void asmrex_cpy2(const long double *src, long double *dst) */
"  movq %rdi, %r8\n"
"  movq %rsi, %r12\n"
"  movq $0, %r9\n"
"  fldt (%r8,%r9,2)\n"      /* src[0] */
"  movq $0, %r13\n"
"  fstpt (%r12,%r13,2)\n"   /* dst[0] */
"  movq $8, %r9\n"
"  fldt (%r8,%r9,2)\n"      /* src[1] (8*2 = 16 bytes) */
"  movq $8, %r13\n"
"  fstpt (%r12,%r13,2)\n"   /* dst[1] */
"  movq $16, %r9\n"
"  fldt (%r8,%r9,2)\n"      /* src[2] */
"  movq $16, %r13\n"
"  fstpt (%r12,%r13,2)\n"   /* dst[2] */
"  ret\n"
);

void asmrex_cpy2(const long double *src, long double *dst);

int main(void) {
  long double src[3] = { 1.5L, -2.25L, 0.125L };
  long double dst[3] = { 0, 0, 0 };
  asmrex_cpy2(src, dst);
  printf("%.3Lf %.3Lf %.3Lf\n", dst[0], dst[1], dst[2]);
  if (dst[0] != 1.5L || dst[1] != -2.25L || dst[2] != 0.125L) return 1;
  return 0;
}
