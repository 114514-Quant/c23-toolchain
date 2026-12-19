// MODE: run
// FEATURES: lang.type.qualifiers
// C23 6.7.3.3: const applies to what follows in the declaration
#include <stdio.h>
int main(void) {
  int v = 5;
  const int *p1 = &v;
  int *const p2 = &v;
  printf("%d\n", *p1);
  v = 6;
  printf("%d\n", *p1);
  *p2 = 7;
  printf("%d\n", *p2);
  return 0;
}
