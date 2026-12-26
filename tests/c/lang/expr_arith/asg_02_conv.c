// FEATURES: lang.expr.assign lang.type.unsigned-wrap
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* truncating conversion on assignment */
  char c = 300;       /* 300 % 256 = 44 */
  printf("%d\n", c);
  short s = 70000;     /* wraps to 4464 */
  printf("%d\n", s);
  /* unsigned wrap */
  unsigned u = -1;
  printf("%u\n", u);
  unsigned char uc = 257;
  printf("%d\n", uc);
  /* double -> int truncates toward zero */
  int i = 2.9;
  printf("%d\n", i);
  i = -2.9;
  printf("%d\n", i);
  /* int -> double exact */
  double d = 3;
  printf("%d\n", (int)d);
  /* long -> int truncation */
  long l = 0x7ffffffffL;
  int t = (int)l;
  printf("%d\n", t);
  /* char signedness on assignment */
  char c2 = 200;      /* implementation-defined per C, but char is signed 8-bit here: -56 */
  printf("%d\n", c2);
  return 0;
}
