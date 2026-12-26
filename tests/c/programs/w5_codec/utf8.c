// utf8.c -- UTF-8 encoder and strict decoder with round trips.
//
// Encodes a table of code points (1..4 bytes), decodes the bytes back,
// and checks every round trip. The decoder rejects overlong forms,
// surrogates, code points above U+10FFFF, truncated sequences and bad
// continuation bytes, mirroring what a real text codec must do.

// FEATURES: lang.prog.text lang.expr.bitwise lang.expr.shift
// FEATURES: lang.stmt.switch lang.type.int-conv
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

typedef struct {
  unsigned cp;   /* code point */
  int nbytes;    /* expected encoded length */
} Case;

/* Encode cp into out (at least 4 bytes). Returns the byte count, or 0
 * when cp is not a scalar value. */
static int utf8_encode(unsigned cp, unsigned char *out) {
  if (cp < 0x80) {
    out[0] = (unsigned char)cp;
    return 1;
  }
  if (cp < 0x800) {
    out[0] = (unsigned char)(0xC0 | (cp >> 6));
    out[1] = (unsigned char)(0x80 | (cp & 0x3F));
    return 2;
  }
  if (cp >= 0xD800 && cp <= 0xDFFF)
    return 0; /* surrogates are not scalar values */
  if (cp < 0x10000) {
    out[0] = (unsigned char)(0xE0 | (cp >> 12));
    out[1] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
    out[2] = (unsigned char)(0x80 | (cp & 0x3F));
    return 3;
  }
  if (cp < 0x110000) {
    out[0] = (unsigned char)(0xF0 | (cp >> 18));
    out[1] = (unsigned char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (unsigned char)(0x80 | (cp & 0x3F));
    return 4;
  }
  return 0;
}

/* Decode one sequence. Returns the code point and sets *len, or
 * returns -1 (and sets *len to the bytes consumed) on invalid input. */
static long utf8_decode(const unsigned char *p, size_t n, int *len) {
  *len = 0;
  if (n == 0)
    return -1;
  unsigned char c = p[0];
  if (c < 0x80) {
    *len = 1;
    return c;
  }
  int need;
  unsigned cp;
  if ((c & 0xE0) == 0xC0) { need = 1; cp = c & 0x1Fu; }
  else if ((c & 0xF0) == 0xE0) { need = 2; cp = c & 0x0Fu; }
  else if ((c & 0xF8) == 0xF0) { need = 3; cp = c & 0x07u; }
  else { *len = 1; return -1; }
  if (n < (size_t)(need + 1)) {
    *len = (int)n;
    return -1;
  }
  for (int i = 1; i <= need; i++) {
    if ((p[i] & 0xC0) != 0x80) {
      *len = i;
      return -1;
    }
    cp = (cp << 6) | (p[i] & 0x3F);
  }
  *len = need + 1;
  if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
    return -1;
  /* reject overlong encodings */
  static const unsigned mins[4] = {0, 0x80, 0x800, 0x10000};
  if (cp < mins[need])
    return -1;
  return (long)cp;
}

static void print_bytes(const unsigned char *p, int n) {
  for (int i = 0; i < n; i++)
    printf("%02X", p[i]);
}

int main(void) {
  static const Case cases[] = {
      {0x000000, 1}, {0x000041, 1}, {0x00007F, 1}, {0x000080, 2},
      {0x0000E9, 2}, {0x0003B1, 2}, {0x0007FF, 2}, {0x000800, 3},
      {0x04E2D, 3}, {0x00D83C, 0}, /* surrogate: not encodable */
      {0x00FFFF, 3}, {0x010000, 4}, {0x01F600, 4}, {0x10FFFF, 4},
      {0x110000, 0}, /* above the maximum: not encodable */
  };
  int nc = (int)(sizeof cases / sizeof cases[0]);
  int ok = 0, tried = 0;
  printf("encode and decode\n");
  for (int i = 0; i < nc; i++) {
    unsigned char buf[8];
    int n = utf8_encode(cases[i].cp, buf);
    tried++;
    if (n == 0) {
      int good = (cases[i].nbytes == 0);
      printf("  U+%06X not encodable  %s\n", cases[i].cp, good ? "ok" : "BAD");
      if (good)
        ok++;
      continue;
    }
    if (n != cases[i].nbytes) {
      printf("  U+%06X got %d bytes, want %d  BAD\n", cases[i].cp, n,
             cases[i].nbytes);
      continue;
    }
    int used = 0;
    long back = utf8_decode(buf, (size_t)n, &used);
    int good = (back == (long)cases[i].cp) && (used == n);
    printf("  U+%06X -> ", cases[i].cp);
    print_bytes(buf, n);
    printf(" (%d) -> U+%06X  %s\n", n, (unsigned)back, good ? "ok" : "BAD");
    if (good)
      ok++;
  }
  printf("round trips: %d/%d\n", ok, tried);

  /* the decoder must reject malformed sequences */
  struct { const char *name; unsigned char bytes[8]; int n; } bad[] = {
      {"overlong slash", {0xC0, 0xAF, 0, 0, 0, 0, 0, 0}, 2},
      {"overlong NUL", {0xC1, 0x80, 0, 0, 0, 0, 0, 0}, 2},
      {"surrogate", {0xED, 0xA0, 0x80, 0, 0, 0, 0, 0}, 3},
      {"truncated", {0xE2, 0x82, 0, 0, 0, 0, 0, 0}, 2},
      {"bad continuation", {0xC3, 0x28, 0, 0, 0, 0, 0, 0}, 2},
      {"above max", {0xF5, 0x80, 0x80, 0x80, 0, 0, 0, 0}, 4},
      {"stray continuation", {0x80, 0, 0, 0, 0, 0, 0, 0}, 1},
  };
  int nb = 7, rejected = 0;
  printf("malformed sequences\n");
  for (int i = 0; i < nb; i++) {
    int used = 0;
    long cp = utf8_decode(bad[i].bytes, (size_t)bad[i].n, &used);
    int rej = (cp == -1);
    printf("  %-18s rejected %s\n", bad[i].name, rej ? "yes" : "NO");
    if (rej)
      rejected++;
  }

  /* a mixed script string round trips through one buffer */
  const char *mixed = "caf\xC3\xA9 \xE4\xB8\xAD\xE6\x96\x87 \xF0\x9F\x98\x80 end";
  unsigned long decoded[64];
  int nd = 0, pos = 0, mlen = (int)strlen(mixed);
  while (pos < mlen) {
    int used = 0;
    long cp = utf8_decode((const unsigned char *)mixed + pos,
                          (size_t)(mlen - pos), &used);
    if (cp < 0)
      break;
    decoded[nd++] = (unsigned long)cp;
    pos += used;
  }
  printf("mixed: %d bytes -> %d code points, consumed %s\n", mlen, nd,
         pos == mlen ? "all" : "PARTIAL");
  printf("first and last: U+%04lX U+%04lX\n", decoded[0], decoded[nd - 1]);

  int all = (ok == tried) && (rejected == nb) && (pos == mlen) && (nd == 13);
  printf("utf8: %s\n", all ? "all checks passed" : "FAILURES PRESENT");
  return all ? 0 : 1;
}
