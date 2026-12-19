// MODE: run
// FEATURES: lang.decl.struct lang.init.struct lang.expr.string-literal-obj
// Objects emitted into .data/.rodata must not overlap: a write to one global never
// changes the bytes of a neighbouring global, whatever their sizes and alignments.
#include <stdio.h>
struct S16 { long a, b; };
static struct S16 g1 = {1, 2};
static char g2[4] = "abc";
static struct S16 g3 = {3, 4};
static char g4[20] = "hello world";
static long g5 = 77;
int main(void) {
  g1.a = 10; g1.b = 20;
  g3.a = 30; g3.b = 40;
  g5 = 78;
  g2[0] = 'A';
  printf("%ld %ld\n", g1.a + g1.b, g3.a + g3.b);
  printf("%s %s %ld\n", g2, g4, g5);
  printf("%d %d\n", (int)sizeof g2, (int)sizeof g4);
  return 0;
}
