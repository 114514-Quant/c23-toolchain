// FEATURES: pp.has-embed
// ORACLE: none
// C23 6.10.9.1: __has_embed is 1 for a located non-empty resource and 0 for
// a resource that cannot be located.
#include <stdio.h>
int main(void) {
  int ok = 1;
#if __has_embed("aux/bytes3.bin") == 1
#else
  ok = 0;
#endif
#if __has_embed("aux/definitely_missing_w5.bin") == 0
#else
  ok = 0;
#endif
  if (!ok) return 1;
  puts("has embed ok");
  return 0;
}
