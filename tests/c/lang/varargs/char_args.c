// FEATURES: lang.func.varargs lang.type.promotion
// MODE: run
#include <stdio.h>
#include <stdarg.h>

static void emit(int n, ...) {
  va_list ap;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    int c = va_arg(ap, int);
    printf("%c:%d ", c, c);
  }
  va_end(ap);
  printf("\n");
}

int main(void) {
  emit(3, 'A', 'b', '7');
  emit(2, 'z', '0');
  return 0;
}
