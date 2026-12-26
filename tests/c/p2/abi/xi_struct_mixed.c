// p2/abi/xi_struct_mixed: structs with one INTEGER and one SSE eightbyte via clang callee
// FEATURES: lang.func.struct-arg lang.func.float-args
// FILES: aux/xi_struct_mixed.s
#include <stdio.h>
struct M1 { int i; double d; };   /* INTEGER, SSE */
struct DM { double d; int i; };   /* SSE, INTEGER (padded to 16) */
extern double m1(struct M1 s);
extern double dm(struct DM s);
extern struct M1 m1scale(struct M1 s, int k);
int main(void) {
  struct M1 a = { 3, 0.5 };
  struct DM b = { 0.25, 7 };
  struct M1 c = m1scale(a, 10);
  printf("%d %d %d %d %d %d\n", (int)m1(a), (int)dm(b), c.i, (int)c.d,
         m1(a) == 3.5, dm(b) == 7.25);
  return 0;
}
