// FEATURES: lang.func.varargs lang.expr.string-literal-obj
// MODE: run
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static int total_len(int n, ...) {
  va_list ap;
  int t = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    const char *s = va_arg(ap, const char *);
    printf("%s", s);
    t += (int)strlen(s);
  }
  va_end(ap);
  printf("\n");
  return t;
}

int main(void) {
  printf("%d\n", total_len(3, "ab", "cde", "fghi"));
  printf("%d\n", total_len(1, "x"));
  return 0;
}
