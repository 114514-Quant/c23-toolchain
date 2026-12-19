// FEATURES: libc.stddef.NULL lang.type.pointer-conv
// MODE: run
// C23 §7.21p4: NULL expands to an implementation-defined null pointer constant.
#include <stddef.h>

int main(void) {
  void *p = NULL;
  int *q = NULL;
  char *r = NULL;
  if (p != (void *)0) return 1;
  if (q != 0) return 2;
  if (r) return 3;
  if (NULL != NULL) return 4;
  if (!p != 1) return 5;
  /* NULL is a null pointer constant usable for any object pointer type. */
  struct S { int x; } *sp = NULL;
  if (sp) return 6;
  return 0;
}
