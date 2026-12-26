// FEATURES: lang.type.bitint lang.decl.struct lang.decl.array-declarator lang.expr.member
// MODE: run
// ORACLE: clang
// _BitInt members in structs and arrays; member arithmetic wraps at the
// member's width.
#include <stdio.h>

struct S {
  unsigned _BitInt(13) a;
  _BitInt(20) b;
  unsigned _BitInt(64) c;
};

int main(void) {
  struct S s;
  s.a = 8191;
  s.b = -500000;
  s.c = 18446744073709551615uwb;
  printf("%u %d %llu\n", (unsigned)s.a, (int)s.b, (unsigned long long)s.c);
  s.a++;
  printf("%u\n", (unsigned)s.a);          // wraps to 0
  s.c += 1uwb;
  printf("%llu\n", (unsigned long long)s.c); // wraps to 0
  unsigned _BitInt(8) arr[4] = {250, 251, 252, 253};
  printf("%u\n", (unsigned)(arr[0] + arr[1])); // 501 mod 256 = 245
  printf("%u\n", (unsigned)(arr[3] + 1uwb));   // 254
  printf("%d\n", (int)sizeof(arr));             // 4
  return 0;
}
