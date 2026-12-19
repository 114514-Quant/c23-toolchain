// FEATURES: lang.lex.keywords
// ORACLE: any
// C23 6.4.1: traditional spelled keywords _Bool, _Alignas, _Alignof,
// _Static_assert, _Thread_local, restrict, inline.
#include <stdio.h>
static inline int add(int a, int b) { return a + b; }
int main(void) {
  _Bool flag = 1;
  _Alignas(16) char buf[8];
  static int tv = 3;
  _Static_assert(sizeof(int) == 4, "int is 4 bytes");
  printf("%d %d %d %d %d\n", (int)flag, (int)sizeof(buf), (int)_Alignof(long), *(&tv), add(2, 3));
  int *restrict p = &tv;
  *p = 4;
  printf("%d %d\n", tv, add(20, 22));
  return 0;
}
