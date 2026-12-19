// FEATURES: libc.stdio.fopen
#include <stdio.h>
int main(void) {
  /* opening a nonexistent file for reading must fail */
  if (fopen("t02_no_such_file.dat", "r") != NULL) return 1;
  if (fopen("t02_no_such_file.dat", "rb") != NULL) return 2;
  return 0;
}
