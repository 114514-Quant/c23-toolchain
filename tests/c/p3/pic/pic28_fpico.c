// FEATURES: lang.prog.multi-file
// MODE: run
// CFLAGS: -fpic
// FILES: aux/pic28_data.c
#include <stdio.h>
extern int ext_data;
int main(void) {
  ext_data += 2;
  printf("%d\n", ext_data);
  return 0;
}
