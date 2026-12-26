// FEATURES: lang.decl.attr-std
// MODE: run
// C23 6.7.13: [[nodiscard]] on a function and on a struct type.
// ORACLE: any
#include <stdio.h>
[[nodiscard]] int compute(int x) { return x * 2; }
struct [[nodiscard]] Result { int code; };
int main(void) {
  int r = compute(21);
  struct Result res = { 7 };
  printf("%d %d\n", r, res.code);
  return 0;
}
