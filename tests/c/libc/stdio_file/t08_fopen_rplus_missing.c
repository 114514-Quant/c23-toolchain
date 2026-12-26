// FEATURES: libc.stdio.fopen
#include <stdio.h>
int main(void) {
  /* "r+" requires an existing file; it never creates one */
  if (fopen("t08_no_such_file.dat", "r+") != NULL) return 1;
  if (fopen("t08_no_such_file.dat", "rb+") != NULL) return 2;
  if (fopen("t08_no_such_file.dat", "r+b") != NULL) return 3;
  return 0;
}
