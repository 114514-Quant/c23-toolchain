// MODE: run
// FEATURES: lang.type.qualifiers
// C23 6.7.3: const and volatile objects
#include <stdio.h>
int main(void) {
  const int c = 10;
  volatile int v = 20;
  int x = c + v;
  printf("%d\n", x);
  printf("%d\n", c == 10);
  v = v + 1;
  printf("%d\n", v);
  return 0;
}
