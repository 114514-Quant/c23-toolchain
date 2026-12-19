// FEATURES: lang.func.prototype-conv lang.type.float-conv lang.type.int-conv
// ORACLE: any
#include <stdio.h>
static int take_int(double d) { return (int)d; }
static unsigned take_u(int i) { return (unsigned)i; }
static unsigned char take_uc(int i) { return (unsigned char)i; }
int main(void) {
  printf("%d\n", take_int(3.99));
  printf("%d\n", take_int(-3.99));
  printf("%u\n", take_u(-1));
  printf("%u\n", take_u(300000));
  printf("%u\n", take_uc(257));
  printf("%u\n", take_uc(-1));
  return 0;
}
