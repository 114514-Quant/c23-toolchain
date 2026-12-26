// FEATURES: lang.type.bitint lang.decl.typedef lang.expr.generic
// MODE: run
// ORACLE: clang
// _BitInt(128) through typedefs and _Generic selection.
#include <stdio.h>
typedef _BitInt(128) i128;
typedef unsigned _BitInt(128) u128;
#define TYPENAME(x) _Generic((x), \
  i128: "i128", u128: "u128", \
  int: "int", long long: "ll", default: "other")
int main(void) {
  i128 a = -5;
  u128 b = 5;
  printf("%s %s %s\n", TYPENAME(a), TYPENAME(b), TYPENAME(1));
  i128 c = a * a;   /* 25 */
  printf("%lld\n", (long long)c);
  u128 d = b * b;
  printf("%llu\n", (unsigned long long)d);
  printf("sz %zu %zu\n", sizeof(i128), sizeof(u128));
  return 0;
}
