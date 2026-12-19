// FEATURES: lang.prog.sort lang.expr.arith lang.expr.bitwise lang.expr.shift lang.stmt.for
// FEATURES: lang.stmt.if lang.decl.array-declarator lang.init.array lang.expr.subscript
// FEATURES: lang.type.unsigned-wrap lang.type.int-conv lang.lex.int-hex lang.expr.sizeof
// EXIT: 0
// ORACLE: any
/* LSD radix sort (base 256) of unsigned 32-bit keys, using counting passes.
 * Verifies the output is sorted and a permutation of the input (sum + xor),
 * then repeats the sort on (key, id) records to prove it is STABLE, and
 * finally sorts the same keys with base 16 for comparison. */
#include <stdio.h>
#include <stdint.h>

#define N 40

static uint32_t input[N] = {
    0x8A53F91Bu, 0x1B9E77A9u, 0xF00DCAFEu, 0x00000001u, 0xDEADBEEFu, 0x7FFFFFFFu,
    0x80000000u, 0x12345678u, 0x9ABCDEF0u, 0x0FEDCBA9u, 0x55AA55AAu, 0xC3C3C3C3u,
    0x00000000u, 0xFFFFFFFFu, 0x2468ACE0u, 0x13579BDFu, 0x77777777u, 0x88888888u,
    0x31415926u, 0x53589793u, 0x6B8E185Eu, 0x2B7E1516u, 0x28AED2A6u, 0xABF71588u,
    0x09CF4F3Cu, 0xA5A5A5A5u, 0x5A5A5A5Au, 0xE0E0E0E0u, 0x1F1F1F1Fu, 0x42424242u,
    0x99887766u, 0x11223344u, 0xCAFEBABEu, 0xFEEDFACEu, 0x0DDC0FFEu, 0x600D600Du,
    0xB16B00B5u, 0x1337C0DEu, 0x0DDE0BADu, 0x98765432u};

static uint32_t tmp[N];

static void radix_pass(uint32_t *src, uint32_t *dst, int shift, int bits) {
  int nb = 1 << bits;
  int count[256];
  for (int i = 0; i < nb; i++) count[i] = 0;
  for (int i = 0; i < N; i++) count[(src[i] >> shift) & (uint32_t)(nb - 1)]++;
  int total = 0;
  for (int b = 0; b < nb; b++) {
    int c = count[b];
    count[b] = total;
    total += c;
  }
  for (int i = 0; i < N; i++) dst[count[(src[i] >> shift) & (uint32_t)(nb - 1)]++] = src[i];
}

int main(void) {
  uint32_t *src = input, *dst = tmp;
  for (int shift = 0; shift < 32; shift += 8) {
    radix_pass(src, dst, shift, 8);
    uint32_t *sw = src;
    src = dst;
    dst = sw;
  }
  int sorted = 1;
  unsigned long long s1 = 0, x1 = 0, s2 = 0, x2 = 0;
  for (int i = 0; i < N; i++) {
    if (i > 0 && src[i - 1] > src[i]) sorted = 0;
    s1 += (unsigned long long)input[i];
    x1 ^= (unsigned long long)input[i];
    s2 += (unsigned long long)src[i];
    x2 ^= (unsigned long long)src[i];
  }
  for (int i = 0; i < N; i++) printf("%08x%c", src[i], i % 10 == 9 ? '\n' : ' ');
  if (N % 10 != 0) putchar('\n');
  printf("sorted=%d perm=%d\n", sorted, s1 == s2 && x1 == x2);
  printf("min=%u max=%u mid=%u\n", src[0], src[N - 1], src[N / 2]);

  /* stability: sort (key, id) pairs where several keys repeat */
  uint32_t keys[N];
  for (int i = 0; i < N; i++) keys[i] = input[i] & 0x0F0F0F0Fu;
  uint32_t ids[N];
  for (int i = 0; i < N; i++) ids[i] = (uint32_t)i;
  for (int shift = 0; shift < 32; shift += 8) {
    int count[256];
    for (int b = 0; b < 256; b++) count[b] = 0;
    for (int i = 0; i < N; i++) count[(keys[i] >> shift) & 0xFFu]++;
    int total = 0;
    for (int b = 0; b < 256; b++) {
      int c = count[b];
      count[b] = total;
      total += c;
    }
    uint32_t kd[N], idd[N];
    for (int i = 0; i < N; i++) {
      int slot = count[(keys[i] >> shift) & 0xFFu]++;
      kd[slot] = keys[i];
      idd[slot] = ids[i];
    }
    for (int i = 0; i < N; i++) {
      keys[i] = kd[i];
      ids[i] = idd[i];
    }
  }
  int stable = 1;
  for (int i = 1; i < N; i++)
    if (keys[i - 1] == keys[i] && ids[i - 1] > ids[i]) stable = 0;
  printf("stable=%d\n", stable);

  /* base-16 passes on the original keys must give the same order */
  uint32_t b16[N];
  for (int i = 0; i < N; i++) b16[i] = input[i];
  uint32_t aux[N];
  uint32_t *p = b16, *q = aux;
  for (int shift = 0; shift < 32; shift += 4) {
    radix_pass(p, q, shift, 4);
    uint32_t *sw = p;
    p = q;
    q = sw;
  }
  int same = 1;
  for (int i = 0; i < N; i++)
    if (p[i] != src[i]) same = 0;
  printf("base16_same=%d\n", same);
  return sorted && stable && same ? 0 : 1;
}
