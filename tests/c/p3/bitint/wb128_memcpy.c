// FEATURES: lang.type.bitint lang.init.string-array
// MODE: run
// ORACLE: clang
// _BitInt(128) objects copy byte-wise like any other object.
#include <stdio.h>
#include <string.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) a = (_BitInt(128))0xdeadbeefcafebabe0123456789abcdefuwb;
  _BitInt(128) b = 0;
  memcpy(&b, &a, sizeof b);
  pl("b", &b, 2);
  _BitInt(128) c;
  memmove(&c, &a, sizeof c);
  pl("c", &c, 2);
  printf("cmp %d\n", memcmp(&a, &b, sizeof a) == 0);
  memset(&b, 0, sizeof b);
  printf("zero %d\n", b == 0);
  return 0;
}
