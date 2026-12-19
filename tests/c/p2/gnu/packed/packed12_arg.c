// FEATURES: lang.gnu.attr-packed lang.gnu.attribute
// MODE: run
#include <stdio.h>

struct __attribute__((packed)) P { char a; int b; short c; };

static struct P mk(char a, int b, short c) {
  struct P p;
  p.a = a;
  p.b = b;
  p.c = c;
  return p;
}

static int sum(struct P p) { return p.a + p.b + p.c; }

int main(void) {
  struct P p = mk(2, 1000, 7);
  printf("%d %d\n", p.a, p.b);
  printf("%d\n", sum(p));
  return 0;
}
