// FEATURES: lang.func.varargs lang.func.va-copy lang.expr.string-literal-obj
// MODE: run
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/* helper joins n strings read from a va_list into out */
static void join(int n, va_list ap, char *out) {
  for (int i = 0; i < n; i++) {
    const char *s = va_arg(ap, const char *);
    strcat(out, s);
  }
}

/* variadic wrapper: forwards its arguments as a va_list */
static void wrap(char *out, const char *first, ...) {
  va_list ap;
  strcpy(out, first);
  va_start(ap, first);
  join(2, ap, out);
  va_end(ap);
}

int main(void) {
  char buf[64];
  wrap(buf, "ab", "cd", "ef");
  printf("%s\n", buf);
  wrap(buf, "x", "y", "z");
  printf("%s\n", buf);
  return 0;
}
