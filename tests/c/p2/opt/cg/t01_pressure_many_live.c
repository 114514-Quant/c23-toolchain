// t01_pressure_many_live: fourteen simultaneously live unsigned values transformed in
// interleaved rounds; every live range spans the whole body, so the register allocator
// must spill instead of reusing a register that is still in use.
#include <stdio.h>
// FEATURES: lang.opt.o2 lang.opt.ssa lang.expr.arith lang.type.uac
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
int main(void) {
  unsigned long a0 = 0x0buLL, a1 = 0x1duLL, a2 = 0x3buLL, a3 = 0x77uLL;
  unsigned long a4 = 0xeeuLL, a5 = 0xdcuLL, a6 = 0xc8uLL;
  unsigned long b0 = 0x93uLL, b1 = 0x27uLL, b2 = 0x4fuLL, b3 = 0x9euLL;
  unsigned long b4 = 0x3duLL, b5 = 0x7buLL, b6 = 0xf6uLL;
  a0 = a0 * 3u + b6; a1 = a1 * 3u + b5; a2 = a2 * 3u + b4; a3 = a3 * 3u + b3;
  a4 = a4 * 3u + b2; a5 = a5 * 3u + b1; a6 = a6 * 3u + b0;
  b0 ^= a6 >> 1; b1 ^= a5 >> 2; b2 ^= a4 >> 2; b3 ^= a3 >> 3;
  b4 ^= a2 >> 4; b5 ^= a1 >> 5; b6 ^= a0 >> 6;
  a0 += b1 ^ b4; a1 += b2 ^ b5; a2 += b3 ^ b6; a3 += b4 ^ b0;
  a4 += b5 ^ b1; a5 += b6 ^ b2; a6 += b0 ^ b3;
  b0 = b0 * 5u + a3; b1 = b1 * 5u + a4; b2 = b2 * 5u + a5; b3 = b3 * 5u + a6;
  b4 = b4 * 5u + a0; b5 = b5 * 5u + a1; b6 = b6 * 5u + a2;
  unsigned long s = a0 + a1 * 2u + a2 * 3u + a3 * 5u + a4 * 7u + a5 * 11u + a6 * 13u
                  + b0 + b1 * 2u + b2 * 3u + b3 * 5u + b4 * 7u + b5 * 11u + b6 * 13u;
  printf("%lu\n", s);
  return 0;
}
