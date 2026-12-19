// FEATURES: lang.type.enum-fixed lang.decl.enum
// ORACLE: any
#include <stdio.h>

enum Small : unsigned char { A = 1, B = 200 };

int main(void) {
  _Static_assert(sizeof(enum Small) == 1, "size");
  enum Small x = B;
  printf("%d %d\n", (int)x, (int)sizeof(enum Small));
  return 0;
}
