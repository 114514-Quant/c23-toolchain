// FEATURES: lang.decl.vla lang.debug.line-table
// CFLAGS: -g
#include <stdio.h>

/* A variable length array adjusts %rsp at runtime; the call frame information
   still describes the frame pointer based CFA. */
int sum_vla(int n) {
  int a[n];
  for (int i = 0; i < n; i++) a[i] = i * i;
  int s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}

int main(void) {
  printf("%d\n", sum_vla(5));
  return 0;
}
