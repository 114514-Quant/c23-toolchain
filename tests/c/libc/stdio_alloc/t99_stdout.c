// FEATURES: libc.stdio.fclose libc.stdio.printf libc.stdio.fflush
// MODE: run
// EXIT: 0
// ORACLE: any
// Closing the three standard streams must not crash or hang: the exit
// flush walks the open list and must skip the closed standard streams
// (they are static objects, not pool slots).
#include <stdio.h>

int main(void) {
  printf("t99_stdout ok\n");
  fflush(stdout);
  fclose(stdout);
  fclose(stdin);
  fclose(stderr);
  return 0;
}
