// t02_pressure_spill_loop: eight values stay live across an array store, a second load
// and an accumulator update inside the loop; the body re-creates the pressure on every
// iteration so the allocator must keep loop-carried state and spill the rest.
#include <stdio.h>
// FEATURES: lang.opt.o2 lang.opt.loop lang.expr.arith lang.expr.bitwise
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
int main(void) {
  unsigned long arr[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  unsigned long acc = 0;
  unsigned long s = 0x9e3779b97f4a7c15uLL;
  for (int i = 0; i < 48; i++) {
    unsigned long d0 = s + 0x0102030405060708uLL;
    unsigned long d1 = d0 * 3u + 0x11u;
    unsigned long d2 = s ^ (s >> 7);
    unsigned long d3 = s * 5u + 0x77u;
    unsigned long d4 = (s << 13) | (s >> 51);
    unsigned long d5 = s / 3u + 1u;
    unsigned long d6 = s % 7u;
    unsigned long d7 = s * s | 1u;
    unsigned long mix = d0 ^ (d1 << 3) ^ (d2 >> 5) ^ (d3 * 7u) ^ (d4 >> 2) ^ (d5 + d6) ^ (d7 >> 9);
    arr[i % 8] = mix;
    acc = acc * 31u + (mix & 0xffu) + arr[(i + 3) % 8] + d6;
    s = s * 6364136223846793005uLL + 1442695040888963407uLL;
  }
  printf("%lu %lu\n", acc, arr[0] ^ arr[7]);
  return 0;
}
