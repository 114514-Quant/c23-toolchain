// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((packed)) P { char a; int b; long c; };

int main(void) {
  struct P p;
  p.a = 1;
  p.b = 0x12345678;
  p.c = 0x123456789abcdef0L;
  printf("%d %d %d\n", p.a, p.b == 0x12345678, p.c == 0x123456789abcdef0L);
  struct P q = { 2, -5, -6 };
  printf("%d %d %ld\n", q.a, q.b, q.c);
  return 0;
}
