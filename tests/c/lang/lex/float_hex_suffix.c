// FEATURES: lang.lex.float-hex lang.lex.float-suffix
// ORACLE: any
#include <stdio.h>
#define F(x) _Generic((x), float: 1, double: 2, long double: 3, default: 0)
int main(void) {
  printf("%d %d %d\n", F(0x1p3f), F(0x1p3), F(0x1p3l));
  printf("%d %d\n", (int)sizeof(0x1p3f), (int)sizeof(0x1p3l));
  printf("%d %d\n", 0x1p3f == 8.0f, 0x1p3l == 8.0l);
  return 0;
}
