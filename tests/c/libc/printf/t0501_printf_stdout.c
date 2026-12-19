/* printf directly to stdout: mixed conversions (expected output in .expected) */
// FEATURES: libc.stdio.printf
// MODE: run
// EXIT: 0
#include <stdio.h>

int main(void) {
  printf("%d %i %u\n", 42, -42, 4294967295u);
  printf("%x %X %o\n", 255u, 255u, 255u);
  printf("[%10s][%-10s][%.2s]\n", "right", "left", "cut");
  printf("%c%c%c\n", 'a', 'b', 'c');
  printf("%+d % d %05d\n", 7, 7, -42);
  printf("%ld %llu\n", -9223372036854775807L - 1, 18446744073709551615ULL);
  printf("100%% done\n");
  return 0;
}
