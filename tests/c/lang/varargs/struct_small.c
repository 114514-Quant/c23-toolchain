// FEATURES: lang.func.varargs lang.func.struct-arg
// MODE: run
#include <stdio.h>
#include <stdarg.h>

struct small { int a, b; };          /* 8 bytes: one INTEGER eightbyte */
struct wide   { long a, b; };        /* 16 bytes: two INTEGER eightbytes */
struct mixed  { double d; int i; };  /* 16 bytes: SSE + INTEGER */
struct big    { long a, b, c; };     /* 24 bytes: passed in memory */

static void walk(int n, ...) {
  va_list ap;
  va_start(ap, n);
  struct small s = va_arg(ap, struct small);
  struct wide w = va_arg(ap, struct wide);
  struct mixed m = va_arg(ap, struct mixed);
  struct big b = va_arg(ap, struct big);
  (void)n;
  printf("%d %d\n", s.a, s.b);
  printf("%ld %ld\n", w.a, w.b);
  printf("%d %d\n", (int)m.d, m.i);
  printf("%ld %ld %ld\n", b.a, b.b, b.c);
  va_end(ap);
}

int main(void) {
  struct small s = {1, 2};
  struct wide w = {30, 40};
  struct mixed m = {5.0, 6};
  struct big b = {7, 8, 9};
  walk(4, s, w, m, b);
  return 0;
}
