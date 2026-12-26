// FEATURES: lang.lex.keywords
// ORACLE: none
// C23 6.4.1: constexpr, typeof, typeof_unqual and nullptr are C23 keywords;
// static_assert may be used with one argument. clang 15 cannot compile this
// file, so the expected output is derived from the clause text.
#include <stdio.h>
int main(void) {
  constexpr int K = 9;
  typeof(int) x = 5;
  typeof_unqual(const int) y = 6;
  void *p = nullptr;
  static_assert(1);
  static_assert(K == 9, "K is nine");
  printf("%d %d %d %d\n", K, x, y, p == (void *)0);
  return 0;
}
