// FEATURES: lang.decl.vla lang.decl.pointer-declarator lang.init.scalar
// MODE: run
// A pointer to a VLA row (`int (*p)[n]`) has a variably-modified type; its
// initializer must still work and p must index like the array it points at.
#include <stdio.h>
int main(void) {
  int n = 3;
  int a[n];
  for (int i = 0; i < n; i++) a[i] = i * i;
  int (*p)[n] = &a;
  (*p)[2] = 9;
  printf("%d %d %d\n", (*p)[0], (*p)[1], (*p)[2]);
  return 0;
}
