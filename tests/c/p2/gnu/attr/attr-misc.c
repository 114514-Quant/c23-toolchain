// FEATURES: lang.gnu.attr-misc lang.gnu.attribute
// MODE: run
#include <stdio.h>
__attribute__((const)) int c1(void) { return 1; }
__attribute__((pure)) int c2(void) { return 2; }
__attribute__((malloc)) void *c3(void) { return 0; }
__attribute__((cold)) int c4(void) { return 4; }
__attribute__((hot)) int c5(void) { return 5; }
__attribute__((nothrow)) int c6(void) { return 6; }
__attribute__((leaf)) int c7(void) { return 7; }
__attribute__((visibility("hidden"))) int hidden_v = 8;
__attribute__((warn_unused_result)) int c9(void) { return 9; }
int main(void) {
  printf("%d%d%d%d%d%d%d %d %d\n", c1(), c2(), c4(), c5(), c6(), c7(), (int)(c3() == 0), hidden_v, c9());
  return 0;
}
