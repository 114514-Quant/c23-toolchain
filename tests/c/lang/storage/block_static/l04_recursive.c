// FEATURES: lang.decl.static-local lang.func.recursion
// A static local in a recursive function is one object shared by all frames.
#include <stdio.h>
int depth(void) { static int d = 0; d++; return d; }
int rec(int n) { depth(); if (n > 1) rec(n - 1); return depth(); }
int main(void) {
  printf("%d\n", rec(3));
  return 0;
}
