// p2/fix/abi/cl_struct_sse: an all-SSE aggregate passed to a variadic function
// goes in two XMM registers (%xmm0/%xmm1 here). The callee follows the real
// ABI and sums the four floats.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.float-args
// FILES: aux/cl_struct_sse.s
#include <stdio.h>
struct F4 { float a, b, c, d; };
extern int vsum4(long n, ...);
int main(void) {
  struct F4 s = { 10.0f, 20.0f, 12.0f, 0.0f };
  printf("%d\n", vsum4(1, s));
  return 0;
}
