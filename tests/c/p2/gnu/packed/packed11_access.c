// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((packed)) P { char a; int b; long l; };

int main(void) {
  struct P p;
  p.a = 1;
  p.b = -123456789;
  p.l = 0x1122334455667788L;
  int b = p.b;
  long l = p.l;
  printf("%d %d\n", p.a, b);
  printf("%lx\n", l & 0xffffffffL);
  printf("%lx\n", (l >> 32) & 0xffffffffL);
  return 0;
}
