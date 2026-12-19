// MODE: run
// FEATURES: lang.type.qualifiers
// C23 6.7.3: const-qualified aggregates
#include <stdio.h>
struct pt { int x; int y; };
int main(void) {
  const struct pt origin = { 0, 1 };
  const int table[3] = { 5, 6, 7 };
  printf("%d\n", origin.x + origin.y);
  printf("%d\n", table[1]);
  printf("%zu\n", sizeof table);
  return 0;
}
