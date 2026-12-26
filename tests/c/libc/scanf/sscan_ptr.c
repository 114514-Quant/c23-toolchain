// FEATURES: libc.stdio.sscanf libc.stdio.sprintf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int v = 0;
  void *p = NULL, *q = NULL;
  char buf[64];
  /* %p output of the same implementation round-trips through %p */
  p = &v;
  sprintf(buf, "%p", p);
  if (sscanf(buf, "%p", &q) != 1) return 1;
  if (q != p) return 2;
  /* NULL round-trips too */
  sprintf(buf, "%p", (void *)0);
  if (sscanf(buf, "%p", &q) != 1) return 3;
  if (q != NULL) return 4;
  return 0;
}
