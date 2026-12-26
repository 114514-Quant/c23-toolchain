// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] && b[i] == a[i]; i++)
    ;
  return a[i] == b[i];
}

int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%hhd", 300);
  if (r != 2 || !eq(b, "44")) return 1;
  r = snprintf(b, sizeof b, "%hhu", 300);
  if (r != 2 || !eq(b, "44")) return 2;
  r = snprintf(b, sizeof b, "%hhd", 128);
  if (r != 4 || !eq(b, "-128")) return 3;
  r = snprintf(b, sizeof b, "%hhd", -1);
  if (r != 2 || !eq(b, "-1")) return 4;
  r = snprintf(b, sizeof b, "%hhu", -1);
  if (r != 3 || !eq(b, "255")) return 5;
  r = snprintf(b, sizeof b, "%hhx", 0xff);
  if (r != 2 || !eq(b, "ff")) return 6;
  r = snprintf(b, sizeof b, "%hhX", 0xff);
  if (r != 2 || !eq(b, "FF")) return 7;
  r = snprintf(b, sizeof b, "%hho", 0xff);
  if (r != 3 || !eq(b, "377")) return 8;
  r = snprintf(b, sizeof b, "%hhx", 300);
  if (r != 2 || !eq(b, "2c")) return 9;
  r = snprintf(b, sizeof b, "%hho", 300);
  if (r != 2 || !eq(b, "54")) return 10;
  r = snprintf(b, sizeof b, "%hhi", 127);
  if (r != 3 || !eq(b, "127")) return 11;
  return 0;
}
