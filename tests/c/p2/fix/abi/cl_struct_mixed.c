// p2/fix/abi/cl_struct_mixed: an aggregate with one INTEGER and one SSE
// eightbyte passed to a variadic function goes in a GP register and an XMM
// register (%rsi / %xmm0 here). The callee follows the real ABI.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.float-args
// FILES: aux/cl_struct_mixed.s
#include <stdio.h>
struct SD { int i; double d; };
extern int vsum(long n, ...);
int main(void) {
  struct SD s = { 30, 12.0 };
  printf("%d\n", vsum(1, s));
  return 0;
}
