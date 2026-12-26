// FEATURES: lang.type.enum-fixed lang.type.unsigned-wrap lang.expr.compound-assign
// MODE: run
// ORACLE: gcc
// Storing an out-of-range value into a fixed-underlying enum converts to the
// underlying type: unsigned underlying types wrap mod 2^width.
#include <stdio.h>

enum E : unsigned char { A = 200 };
enum U32 : unsigned int { B = 4294967295u };

int main(void) {
  enum E e = A;
  e = 300;                    // 300 mod 256 = 44
  printf("%d\n", (int)e);
  e = A;
  e += 100;                   // 300 mod 256 = 44
  printf("%d\n", (int)e);
  enum U32 f = B;
  f += 1;                     // wraps to 0
  printf("%u\n", f);
  f -= 2;                     // wraps to 4294967294
  printf("%u\n", f);
  printf("%d %d\n", e < 255, f > 0);
  return 0;
}
