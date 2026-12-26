// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
typedef struct { long a, b, c; } L3;
typedef struct { char s[20]; } S20;
static long sum3(L3 s) { return s.a + s.b + s.c; }
static int last_char(S20 s) { return s.s[19]; }
static long sum3_mixed(int pre, L3 s, int post) { return pre + s.a + s.b + s.c + post; }
int main(void) {
  L3 t = {1, 2, 3};
  S20 u = {{'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j',
            'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 'Z'}};
  printf("%d %d\n", (int)sizeof(L3), (int)sizeof(S20));
  printf("%ld\n", sum3(t));
  printf("%d\n", last_char(u));
  printf("%ld\n", sum3_mixed(10, t, 100));
  return 0;
}
