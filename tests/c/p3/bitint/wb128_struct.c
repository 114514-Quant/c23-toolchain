// FEATURES: lang.type.bitint lang.decl.struct lang.init.struct
// MODE: run
// ORACLE: clang
/* _BitInt(128) struct members: layout, assignment, member access. */
#include <stdio.h>
struct pair { _BitInt(128) x; int tag; _BitInt(128) y; };
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  struct pair p = { -7, 42, 0x0123456789abcdef1111222233334444wb };
  struct pair q = p;                       /* struct copy moves both limbs */
  q.x = q.x + q.y;
  printf("%lld %d %d\n", (long long)p.x, p.tag, (int)(q.tag == 42));
  pl("px", &p.x, 2); pl("qy", &q.y, 2); pl("qx", &q.x, 2);
  return 0;
}
