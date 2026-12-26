/* bench/search.c — string search in a byte buffer (PH2-OPT-BENCH).
 *
 * Builds a 4 MB byte buffer from a deterministic LCG, plants PATS distinct
 * 8-byte patterns in it, then counts occurrences of every pattern with a
 * naive first-byte + memcmp search.  Exercises byte loads, memcmp-style
 * loops and branch misprediction.
 * Self-contained: only <stdio.h>/<stdlib.h>/<stdint.h>/<string.h>.
 * Deterministic.  Output: one line "CHECK: <u64>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define BUF (4u << 20)
#define PATS 64
#define PATLEN 8

static unsigned long long rs = 0x243F6A8885A308D3ULL;
static unsigned int rnd(void) {
  rs = rs * 6364136223846793005ULL + 1442695040888963407ULL;
  return (unsigned int)(rs >> 33);
}

int main(void) {
  unsigned char *buf = malloc(BUF);
  unsigned char pat[PATS][PATLEN];
  if (!buf) { puts("search: OOM"); return 1; }
  for (unsigned int i = 0; i < BUF; i++) buf[i] = (unsigned char)(rnd() >> 16);

  /* plant each pattern at a distinct offset so every pattern matches */
  for (int p = 0; p < PATS; p++) {
    for (int j = 0; j < PATLEN; j++) pat[p][j] = (unsigned char)(rnd() >> 16);
    unsigned int off = (rnd() % (BUF - 16u)) & ~3u;
    memcpy(buf + off, pat[p], PATLEN);
  }

  unsigned long long hits = 0, bytes = 0;
  for (int p = 0; p < PATS; p++) {
    unsigned char b0 = pat[p][0];
    for (unsigned int i = 0; i + PATLEN <= BUF; i++) {
      bytes++;
      if (buf[i] == b0 && memcmp(buf + i, pat[p], PATLEN) == 0)
        hits++;
    }
  }

  printf("search %u KB x %d patterns\n", BUF >> 10, PATS);
  printf("CHECK: %llu\n", hits * 1000003ULL + bytes);
  free(buf);
  return 0;
}
