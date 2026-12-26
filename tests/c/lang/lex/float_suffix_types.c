// FEATURES: lang.lex.float-suffix
// ORACLE: any
#include <stdio.h>
#define F(x) _Generic((x), float: 1, double: 2, long double: 3, default: 0)
int main(void) {
  printf("%d %d %d\n", F(1.5f), F(1.5), F(1.5l));
  printf("%d %d %d\n", F(1.5F), F(.5), F(2.));
  printf("%d %d %d\n", (int)sizeof(1.5f), (int)sizeof(1.5), (int)sizeof(1.5l));
  return 0;
}
