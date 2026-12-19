/* bench/crc32.c — table-driven CRC-32 (PH2-OPT-BENCH).
 *
 * Computes the reflected CRC-32 (polynomial 0xEDB88320) of a 4 MB buffer,
 * REPS times with a different final XOR per pass so each pass is live.
 * Exercises table lookups, byte loads and a tight dependency chain.
 * Self-contained: builds its own table at startup.  Deterministic.
 * Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define BUF (4u << 20)
#define REPS 16

static uint32_t table[256];

static void make_table(void) {
  for (uint32_t i = 0; i < 256; i++) {
    uint32_t c = i;
    for (int k = 0; k < 8; k++)
      c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : (c >> 1);
    table[i] = c;
  }
}

static uint32_t crc32_buf(const unsigned char *p, unsigned int n, uint32_t crc) {
  crc ^= 0xFFFFFFFFu;
  for (unsigned int i = 0; i < n; i++)
    crc = table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
  return crc ^ 0xFFFFFFFFu;
}

int main(void) {
  make_table();
  unsigned char *buf = malloc(BUF);
  if (!buf) { puts("crc: OOM"); return 1; }
  unsigned long long rs = 0x243F6A8885A308D3ULL;
  for (unsigned int i = 0; i < BUF; i++) {
    rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
    buf[i] = (unsigned char)(rs >> 33);
  }

  uint32_t crc = 0;
  for (int rep = 0; rep < REPS; rep++)
    crc = crc32_buf(buf, BUF, crc + (uint32_t)rep);

  printf("crc32 over %u KB x %d\n", BUF >> 10, REPS);
  printf("CHECK: %llu\n", (unsigned long long)crc);
  free(buf);
  return 0;
}
