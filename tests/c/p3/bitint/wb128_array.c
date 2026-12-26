// FEATURES: lang.type.bitint lang.decl.array-declarator lang.init.array
// MODE: run
// ORACLE: clang
/* Arrays of _BitInt(128): indexing, loops, aggregate initialization. */
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) a[3] = {1, -1, (_BitInt(128))0xdeadbeefcafebabe0123456789abcdefuwb};
  _BitInt(128) sum = 0;
  for (int i = 0; i < 3; i++) sum += a[i];
  pl("a0", &a[0], 2); pl("a1", &a[1], 2); pl("a2", &a[2], 2); pl("sum", &sum, 2);
  a[1] = a[0] << 100;
  pl("a1", &a[1], 2);
  printf("%d %d\n", (int)(a[0] == 1), (int)(sum == a[2]));
  return 0;
}
