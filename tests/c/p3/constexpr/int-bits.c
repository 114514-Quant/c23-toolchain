// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
constexpr unsigned M = 0xF0u;
constexpr int S = 4;
int main(void) {
  printf("%u %u %u %u\n", M >> S, M << 1, M & 0x0Fu, M | 0x0Fu);
  return 0;
}
