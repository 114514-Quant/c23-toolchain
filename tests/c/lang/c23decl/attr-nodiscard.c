// FEATURES: lang.decl.attributes lang.decl.attr-std
// MODE: run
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
