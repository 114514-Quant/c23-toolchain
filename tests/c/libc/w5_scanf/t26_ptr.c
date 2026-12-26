// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %p round-trips through the implementation's own %p */
#include <stdio.h>
int main(void) {
  int v = 0;
  void *p = NULL, *q = NULL;
  char buf[64];
  p = &v;
  sprintf(buf, "%p", p);
  if (sscanf(buf, "%p", &q) != 1) return 1;
  if (q != p) return 2;
  sprintf(buf, "%p", (void *)0);
  if (sscanf(buf, "%p", &q) != 1) return 3;
  if (q != (void *)0) return 4;
  return 0;
}
