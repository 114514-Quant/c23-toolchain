/* printf/fprintf return values: number of characters transmitted */
// FEATURES: libc.stdio.printf libc.stdio.fprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  int r;
  r = printf("abc");
  if (r != 3) return 1;
  r = printf("[%d]", r);
  if (r != 3) return 2;
  r = fprintf(stdout, "xy");
  if (r != 2) return 3;
  r = printf("");
  if (r != 0) return 4;
  r = fprintf(stdout, "%d%s", 12, "ab");
  if (r != 4) return 5;
  return 0;
}
