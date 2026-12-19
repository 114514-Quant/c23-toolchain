// FEATURES: pp.paste
// MODE: run
// EXIT: 0
// Pasted identifiers name enum constants.
#include <stdio.h>
#define CAT(a, b) a##b
#define E(n) CAT(E_, n)
enum { E_x, E_y, E_z };
int main(void) {
  printf("%d %d %d\n", E(x), E(y), E(z));
  return 0;
}
