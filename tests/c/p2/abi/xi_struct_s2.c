// p2/abi/xi_struct_s2: 16-byte struct (two SSE eightbytes) via clang callee
// FEATURES: lang.func.struct-arg lang.func.float-args
// FILES: aux/xi_struct_s2.s
#include <stdio.h>
struct S2 { double x, y; };
extern struct S2 s2add(struct S2 a, struct S2 b);
int main(void) {
  struct S2 a = { 1.5, 2.5 }, b = { 10.0, 20.0 };
  struct S2 r = s2add(a, b);
  printf("%d %d %d %d\n", (int)r.x, (int)r.y, r.x == 11.5, r.y == 22.5);
  return 0;
}
