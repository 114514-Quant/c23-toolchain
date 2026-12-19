// FEATURES: libc.inttypes.SCNi8 libc.inttypes.SCNi16 libc.inttypes.SCNi32 libc.inttypes.SCNi64
// MODE: run
// EXIT: 0
// C23 7.8.1: SCNi* accepts 0x/0/decimal forms like %i.
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  int8_t a;
  int16_t b;
  int32_t c;
  int64_t d;
  int n = sscanf("0x7f 017 42 -0x10",
                 "%" SCNi8 " %" SCNi16 " %" SCNi32 " %" SCNi64, &a, &b, &c, &d);
  printf("n=%d\n", n);
  printf("%" PRId8 " %" PRId16 " %" PRId32 " %" PRId64 "\n", a, b, c, d);
  return 0;
}
