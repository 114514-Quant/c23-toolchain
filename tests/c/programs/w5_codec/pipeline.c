// pipeline.c -- a compression pipeline with checksums at every stage.
//
// Byte-level run-length coding followed by base64, with a CRC-32
// fingerprint of the original data, the RLE token stream and the
// base64 text. The pipeline is then run backwards and every stage
// must reproduce the previous one exactly.

// FEATURES: lang.prog.data-structures lang.prog.text lang.decl.struct
// FEATURES: lang.expr.bitwise lang.expr.subscript lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

/* ---------- byte run-length coding ---------- */

typedef struct {
  unsigned char count;
  unsigned char value;
} Pair;

static size_t rle_encode(const unsigned char *s, size_t n, Pair *out) {
  size_t o = 0, i = 0;
  while (i < n) {
    unsigned run = 1;
    while (i + run < n && s[i + run] == s[i] && run < 255)
      run++;
    out[o].count = (unsigned char)run;
    out[o].value = s[i];
    o++;
    i += run;
  }
  return o;
}

static size_t rle_decode(const Pair *p, size_t np, unsigned char *out) {
  size_t o = 0;
  for (size_t i = 0; i < np; i++)
    for (unsigned k = 0; k < p[i].count; k++)
      out[o++] = p[i].value;
  return o;
}

/* ---------- base64 ---------- */

static const char alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

static size_t b64_encode(const unsigned char *in, size_t n, char *out) {
  size_t o = 0, i = 0;
  while (i + 3 <= n) {
    unsigned w = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8) |
                 (unsigned)in[i + 2];
    out[o++] = alphabet[(w >> 18) & 63u];
    out[o++] = alphabet[(w >> 12) & 63u];
    out[o++] = alphabet[(w >> 6) & 63u];
    out[o++] = alphabet[w & 63u];
    i += 3;
  }
  size_t rem = n - i;
  if (rem == 1) {
    unsigned w = (unsigned)in[i] << 16;
    out[o++] = alphabet[(w >> 18) & 63u];
    out[o++] = alphabet[(w >> 12) & 63u];
    out[o++] = '=';
    out[o++] = '=';
  } else if (rem == 2) {
    unsigned w = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8);
    out[o++] = alphabet[(w >> 18) & 63u];
    out[o++] = alphabet[(w >> 12) & 63u];
    out[o++] = alphabet[(w >> 6) & 63u];
    out[o++] = '=';
  }
  return o;
}

/* ---------- crc32 (same polynomial as the standalone test) ---------- */

static unsigned long crc_table[256];

static void crc32_init(void) {
  for (unsigned long i = 0; i < 256; i++) {
    unsigned long c = i;
    for (int k = 0; k < 8; k++)
      c = (c & 1ul) ? (0xEDB88320ul ^ (c >> 1)) : (c >> 1);
    crc_table[i] = c;
  }
}

static unsigned long crc32_buf(const unsigned char *p, size_t n) {
  unsigned long c = 0xFFFFFFFFul;
  for (size_t i = 0; i < n; i++)
    c = crc_table[(c ^ p[i]) & 0xFFul] ^ (c >> 8);
  return c ^ 0xFFFFFFFFul;
}

int main(void) {
  crc32_init();

  /* three inputs: run-heavy text, extreme runs, and pseudo random bytes */
  unsigned char inputs[3][512];
  size_t lens[3];

  const char *t1 = "toolloooolllll   baaaseeeeeee64 pipeline";
  size_t n1 = strlen(t1);
  memcpy(inputs[0], t1, n1);
  lens[0] = n1;

  int p = 0;
  for (int i = 0; i < 100; i++) inputs[1][p++] = 'x';
  inputs[1][p++] = 'y';
  for (int i = 0; i < 200; i++) inputs[1][p++] = 'z';
  for (int i = 0; i < 50; i++) inputs[1][p++] = 'q';
  lens[1] = (size_t)p;

  unsigned state = 0x2463534u;
  for (int i = 0; i < 300; i++) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    inputs[2][i] = (unsigned char)(state & 15u);
  }
  lens[2] = 300;

  const char *names[3] = {"text", "runs", "random"};
  for (int c = 0; c < 3; c++) {
    Pair pairs[512];
    unsigned char serial[1024], decoded[512];
    char b64[2048];
    size_t np = rle_encode(inputs[c], lens[c], pairs);
    for (size_t i = 0; i < np; i++) {
      serial[2 * i] = pairs[i].count;
      serial[2 * i + 1] = pairs[i].value;
    }
    size_t sn = 2 * np;
    size_t blen = b64_encode(serial, sn, b64);
    b64[blen] = 0;

    unsigned long crc_in = crc32_buf(inputs[c], lens[c]);
    unsigned long crc_rle = crc32_buf(serial, sn);
    unsigned long crc_b64 = crc32_buf((const unsigned char *)b64, blen);

    size_t back = rle_decode(pairs, np, decoded);
    int ok = (back == lens[c]) && (memcmp(decoded, inputs[c], lens[c]) == 0);

    printf("%s: %zu bytes, %zu pairs, rle %zu bytes, b64 %zu chars\n", names[c],
           lens[c], np, sn, blen);
    printf("  crc32: input %08lX, rle %08lX, b64 %08lX\n", crc_in, crc_rle,
           crc_b64);
    printf("  roundtrip %s, size %u%% of input\n", ok ? "ok" : "BAD",
           (unsigned)(100 * sn / lens[c]));
    if (c == 0)
      printf("  b64: %s\n", b64);
  }

  printf("pipeline: done\n");
  return 0;
}
