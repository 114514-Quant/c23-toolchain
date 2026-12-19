// FEATURES: lang.type.bool
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", (int)(bool)0, (int)(bool)1, (int)(bool)-2);
  printf("%d %d\n", (int)(bool)0L, (int)(bool)0u);
  printf("%d %d\n", (int)(bool)(char)0, (int)(bool)(char)'a');
  printf("%d %d\n", (int)(bool)(void *)0, (int)(bool)"a");
  return 0;
}
