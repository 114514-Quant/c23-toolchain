// FEATURES: lang.lex.keywords
// ORACLE: none
#include <stdio.h>
int main(void) {
  alignas(16) char buf[8];
  printf("%d %d\n", (int)sizeof(buf), (int)alignof(long));
  static_assert(1, "message");
  typeof(int) x = 5;
  typeof_unqual(const int) y = 6;
  constexpr int K = 9;
  printf("%d %d %d\n", x, y, K);
  return 0;
}
