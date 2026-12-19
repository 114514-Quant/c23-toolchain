// FEATURES: libc.stdio.fopen
#include <stdio.h>
int main(void) {
  /* 7.31.5.3: "r" on a nonexistent file fails */
  if (fopen("t01_no_such.dat", "r") != NULL) return 1;
  if (fopen("t01_no_such.dat", "rb") != NULL) return 2;
  return 0;
}
