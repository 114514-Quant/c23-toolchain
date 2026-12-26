#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.stmt.while lang.expr.arith
// ORACLE: any
static void mycopy(char *dst, const char *src, int n) {
  int i = 0;
  while (i < n) { dst[i] = src[i]; i++; }
}
int main(void) {
  char a[8] = "abcdefg", b[8];
  mycopy(b, a, 8);
  char *p = b;
  while (*p) putchar(*p++);
  putchar('\n');
  printf("%d\n", b[3]);
  return 0;
}
