// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_bswap16(0x1234));
  printf("%x\n", __builtin_bswap32(0x12345678u));
  printf("%lx\n", __builtin_bswap64(0x123456789abcdef0L));
  printf("%x\n", __builtin_bswap32(__builtin_bswap32(0xdeadbeefu)));
  return 0;
}
