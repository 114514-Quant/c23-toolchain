// p2/opt/loop/loop_forms: the same accumulation written with for, while and
// do-while, with continue and break, must produce the same values; optimising
// any one form must not change its result.
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.do lang.stmt.break-continue lang.opt.loop
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long sum_for(int n) {
  long s = 0;
  for (int i = 0; i < n; i++) {
    if (i == 3) continue;
    if (i == 8) break;
    s += i * i;
  }
  return s;
}

static long sum_while(int n) {
  long s = 0;
  int i = 0;
  while (i < n) {
    if (i == 3) { i++; continue; }
    if (i == 8) break;
    s += i * i;
    i++;
  }
  return s;
}

static long sum_dowhile(int n) {
  long s = 0;
  int i = 0;
  if (n <= 0) return 0; /* do-while would run once */
  do {
    if (i == 3) { i++; continue; }
    if (i == 8) break;
    s += i * i;
    i++;
  } while (i < n);
  return s;
}

int main(void) {
  long a = sum_for(12);
  long b = sum_while(12);
  long c = sum_dowhile(12);
  long d = sum_for(0);
  long e = sum_while(0);
  printf("%ld %ld %ld %ld %ld %d\n", a, b, c, d, e, a == b && b == c);
  return 0;
}
