// FEATURES: libc.stddef.NULL lang.type.void-ptr lang.expr.equality
// MODE: run
#include <stddef.h>

int main(void) {
  int x = 3;
  int *p = NULL;
  char *q = NULL;
  void *v = NULL;

  if (p != NULL) return 1;
  if (q) return 2;
  if (v != (void *)0) return 3;
  if (NULL == 0 ? 0 : 1) return 4; /* NULL is a null pointer constant */
  if (!NULL != 1) return 5;
  p = &x;
  if (p == NULL) return 6;
  if (*p != 3) return 7;
  if (NULL != NULL) return 8;
  return 0;
}
