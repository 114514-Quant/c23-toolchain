// FEATURES: lang.stmt.goto lang.stmt.switch
// MODE: run
#include <stdio.h>
int main(void) {
  int x = 2;
  switch (x) {
  case 1:
    printf("one\n");
    break;
  case 2:
    goto found; /* leave the switch via goto */
  default:
    printf("other\n");
    break;
  }
  printf("not reached\n");
  return 0;
found:
  printf("found\n");
  return 0;
}
