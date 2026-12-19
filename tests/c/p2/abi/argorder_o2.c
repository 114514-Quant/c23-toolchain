// p2/abi/argorder_o2: call arguments whose operands need a temporary (string/global/slot
// addresses, large immediates, float constants, aggregates) do not clobber argument registers
// written before them (FIX-P2-MAN4, ELEC-500).
// FEATURES: lang.func.many-args lang.func.float-args
// CFLAGS: -O2
#include <stdio.h>
#include <string.h>

struct P { long a, b; };
struct Q { double x; long n; };

static char g1[] = "one", g2[] = "two", g3[] = "three", g4[] = "four";
static long gl[4] = {10, 20, 30, 40};

__attribute__((noinline)) static long six(const char *a, const char *b, const char *c,
                                          const char *d, long *e, long *f) {
  return (long)strlen(a) * 100000 + (long)strlen(b) * 10000 + (long)strlen(c) * 1000 +
         (long)strlen(d) * 100 + *e + *f;
}

__attribute__((noinline)) static long eight(const char *a, long k, const char *b, long *c,
                                            const char *d, long big, const char *e, long *f) {
  return (long)a[0] + k + (long)b[1] + *c + (long)d[2] + (big >> 32) + (long)e[0] + *f;
}

__attribute__((noinline)) static double mix(double x, const char *s, double y, struct P p,
                                            struct Q q, long *r, double z) {
  return x + (double)strlen(s) + y + (double)(p.a + p.b) + q.x + (double)q.n + (double)*r + z;
}

int main(void) {
  char buf[64];
  long local = 5;
  int r = snprintf(buf, sizeof buf, "%s=%d", "x", -1);
  printf("%d [%s]\n", r, buf);
  r = snprintf(buf, sizeof buf, "%s/%s/%s/%s %d", g1, g2, g3, g4, -7);
  printf("%d [%s]\n", r, buf);
  printf("%ld\n", six(g1, g2, g3, g4, &gl[1], &local));
  printf("%ld\n", eight(g1, -3, g2, &gl[2], g3, 0x500000000L, g4, &local));
  struct P p = {1, 2};
  struct Q q = {0.5, 4};
  printf("%ld\n", (long)(mix(1.25, g3, 2.5, p, q, &gl[3], 0.25) * 100.0));
  return 0;
}
