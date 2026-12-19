// FEATURES: lang.init.scalar lang.decl.enum
#include <stdio.h>
enum Color { RED, GREEN = 10, BLUE };
enum Color c1 = BLUE;
static int table[3] = {RED, GREEN, BLUE};
int main(void) {
  printf("%d %d %d\n", c1, table[0], table[2]);
  printf("%d\n", GREEN + BLUE);
  return 0;
}
