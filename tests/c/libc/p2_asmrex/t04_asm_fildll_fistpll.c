// t04: 64-bit integer <-> long double conversions through %r13/%r14 base
// registers (fildll/fistpll memory forms).
#include <stdio.h>
// FEATURES: lang.gnu.asm-basic lang.type.long-double libc.stdio.printf

__asm__(
".text\n"
".globl asmrex_i2ld\n"
"asmrex_i2ld:\n"            /* void asmrex_i2ld(const long long *in, long double *out) */
"  pushq %r13\n"
"  pushq %r14\n"
"  movq %rdi, %r13\n"
"  movq %rsi, %r14\n"
"  fildll 0(%r13)\n"
"  fstpt 0(%r14)\n"
"  popq %r14\n"
"  popq %r13\n"
"  ret\n"
".globl asmrex_ld2i\n"
"asmrex_ld2i:\n"            /* void asmrex_ld2i(const long double *in, long long *out) */
"  pushq %r13\n"
"  pushq %r14\n"
"  movq %rdi, %r13\n"
"  movq %rsi, %r14\n"
"  fldt 0(%r13)\n"
"  fistpll 0(%r14)\n"
"  popq %r14\n"
"  popq %r13\n"
"  ret\n"
);
void asmrex_i2ld(const long long *in, long double *out);
void asmrex_ld2i(const long double *in, long long *out);

int main(void) {
  long long i = -1234567890123LL;
  long double x = 0;
  long long j = 0;
  asmrex_i2ld(&i, &x);
  asmrex_ld2i(&x, &j);
  printf("%lld %.1Lf %lld\n", i, x, j);
  return 0;
}
