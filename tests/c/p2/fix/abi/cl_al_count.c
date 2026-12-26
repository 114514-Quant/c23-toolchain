// p2/fix/abi/cl_al_count: for a variadic call, %al must hold the number of
// vector registers used by ALL arguments, including the SSE eightbytes of
// register-class aggregates. val(1, s, 5.0) with s = struct SD{int,double}:
// s.d uses xmm0 and the double uses xmm1, so %al == 2. The callee returns %al.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.float-args
// FILES: aux/cl_al_count.s
#include <stdio.h>
struct SD { int i; double d; };
extern int val(long n, ...);
int main(void) {
  struct SD s = { 30, 12.0 };
  printf("%d\n", val(1, s, 5.0));
  return 0;
}
