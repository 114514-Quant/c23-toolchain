// FEATURES: lang.gnu.attr-noreturn lang.gnu.attribute
// MODE: run
// EXIT: 7
#include <stdio.h>
#include <stdlib.h>

__attribute__((noreturn)) void die(int c) { exit(c); }

int main(void) {
  printf("before\n");
  die(7);
  return 0;
}
