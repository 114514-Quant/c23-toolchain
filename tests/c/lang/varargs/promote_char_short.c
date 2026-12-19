// FEATURES: lang.func.varargs lang.type.promotion
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* char and short arguments are promoted to int; read back as int */
static void show(int n, ...) {
  va_list ap;
  va_start(ap, n);
  for (int i = 0; i < n; i++)
    printf("%d ", va_arg(ap, int));
  va_end(ap);
  printf("\n");
}

int main(void) {
  char c = 100;
  signed char sc = -5;
  unsigned char uc = 200;
  short s = -300;
  unsigned short us = 40000;
  show(5, c, sc, uc, s, us);
  show(3, (char)65, (short)-1, (unsigned short)65535);
  return 0;
}
