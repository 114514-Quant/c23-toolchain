// p2/review/cg/rv_variadic_al_sse_count: for a variadic call, %al must hold
// the number of vector registers used by the named + variadic arguments.
// val(1, s, 5.0) with s = struct SD{int i; double d}: s.d uses xmm0 and the
// double uses xmm1, so %al == 2. c23cc forces s to MEMORY, so it computes
// %al == 1.
// FEATURES: lang.func.varargs lang.func.float-args lang.func.struct-arg
// FILES: aux/rv_al_sse_count.s
#include <stdio.h>
struct SD { int i; double d; };
extern int val(long n, ...);
int main(void) {
  struct SD s = { 30, 12.0 };
  printf("%d\n", val(1, s, 5.0));
  return 0;
}
