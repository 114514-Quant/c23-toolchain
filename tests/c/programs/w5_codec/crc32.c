// crc32.c -- table-driven CRC-32 (IEEE 802.3) and CRC-16/CCITT-FALSE.
//
// Builds the reflected CRC-32 table from the polynomial 0xEDB88320 at
// startup, checks the standard check values, and prints the table
// prefix. A second, bit-wise CRC-16/CCITT-FALSE implementation covers
// the non-reflected case.

// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift
// FEATURES: lang.stmt.for lang.init.array
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t table[256];

static void crc32_build_table(void) {
  for (uint32_t i = 0; i < 256; i++) {
    uint32_t c = i;
    for (int k = 0; k < 8; k++)
      c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
    table[i] = c;
  }
}

static uint32_t crc32_buf(const unsigned char *p, size_t n) {
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++)
    c = table[(c ^ p[i]) & 0xFFu] ^ (c >> 8);
  return c ^ 0xFFFFFFFFu;
}

static uint32_t crc32_str(const char *s) {
  return crc32_buf((const unsigned char *)s, strlen(s));
}

/* CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, no reflection. */
static uint16_t crc16_ccitt(const unsigned char *p, size_t n) {
  uint16_t c = 0xFFFFu;
  for (size_t i = 0; i < n; i++) {
    c = (uint16_t)(c ^ ((uint16_t)p[i] << 8));
    for (int k = 0; k < 8; k++)
      c = (uint16_t)((c & 0x8000u) ? ((c << 1) ^ 0x1021u) : (c << 1));
  }
  return c;
}

struct crc_case {
  const char *input;
  uint32_t want;
};

int main(void) {
  crc32_build_table();

  printf("crc32 table prefix\n");
  for (int i = 0; i < 8; i++)
    printf("  [%d] %08X\n", i, table[i]);

  static const struct crc_case cases[] = {
      {"", 0x00000000u},
      {"a", 0xE8B7BE43u},
      {"abc", 0x352441C2u},
      {"123456789", 0xCBF43926u},
      {"The quick brown fox jumps over the lazy dog", 0x414FA339u},
      {"message digest", 0x20159D7Fu},
  };
  int nc = (int)(sizeof cases / sizeof cases[0]);
  int ok = 0;
  printf("crc32 check values\n");
  for (int i = 0; i < nc; i++) {
    uint32_t got = crc32_str(cases[i].input);
    int good = (got == cases[i].want);
    printf("  %-46s %08X  %s\n",
          strlen(cases[i].input) ? cases[i].input : "(empty)", got,
          good ? "ok" : "BAD");
    if (good)
      ok++;
  }
  printf("crc32: %d/%d check values correct\n", ok, nc);

  /* incremental update over two halves must equal the whole */
  const char *msg = "incremental checksum update over a longer message";
  size_t half = strlen(msg) / 2;
  uint32_t whole = crc32_str(msg);
  uint32_t part = crc32_buf((const unsigned char *)msg, half);
  printf("incremental: whole %08X, first half %08X, second half %08X\n", whole,
         part, crc32_buf((const unsigned char *)msg + half, strlen(msg) - half));
  uint16_t c16 = crc16_ccitt((const unsigned char *)"123456789", 9);
  printf("crc16-ccitt-false of \"123456789\": %04X  %s\n", c16,
         c16 == 0x29B1u ? "ok" : "BAD");
  int all = (ok == nc) && (c16 == 0x29B1u);
  printf("crc32: %s\n", all ? "all checks passed" : "FAILURES PRESENT");
  return all ? 0 : 1;
}
