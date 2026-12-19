// FEATURES: lang.decl.enum
// MODE: run
// ORACLE: any
// Enumerator values: implicit increment from the previous value, explicit
// values, negative values, and references to earlier enumerators.
#include <stdio.h>

enum Color { RED, GREEN = 5, BLUE, WHITE = -3, BLACK };

int main(void) {
  printf("%d %d %d %d %d\n", RED, GREEN, BLUE, WHITE, BLACK);
  enum Color c = BLUE;
  printf("%d\n", c);
  printf("%d\n", c == 6);
  enum Big { A = 100, B = A + 40, C = B * 2 };
  printf("%d %d %d\n", A, B, C);
  return 0;
}
