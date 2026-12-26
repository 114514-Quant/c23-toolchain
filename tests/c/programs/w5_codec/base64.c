// base64.c -- RFC 4648 base64 codec with strict validation and round trips.
//
// Encodes the RFC 4648 test vectors plus a longer text, decodes every
// result back, and compares byte for byte. The decoder is strict: the
// input length must be a multiple of four, every character must come
// from the standard alphabet, padding is only allowed in the final
// group, and a lone '=' in the third position is rejected.

// FEATURES: lang.prog.text lang.expr.arith lang.expr.bitwise lang.expr.shift
// FEATURES: lang.stmt.for lang.stmt.while lang.decl.array-declarator
// FEATURES: lang.expr.subscript lang.type.int-conv
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <string.h>

static const char alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789+/";

static char enc_char(unsigned v) {
  return alphabet[v & 63u];
}

static int dec_value(char c) {
  if (c >= 'A' && c <= 'Z')
    return c - 'A';
  if (c >= 'a' && c <= 'z')
    return c - 'a' + 26;
  if (c >= '0' && c <= '9')
    return c - '0' + 52;
  if (c == '+')
    return 62;
  if (c == '/')
    return 63;
  return -1;
}

static size_t b64_encode(const unsigned char *in, size_t n, char *out) {
  size_t o = 0, i = 0;
  while (i + 3 <= n) {
    unsigned w = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8) |
                 (unsigned)in[i + 2];
    out[o++] = enc_char(w >> 18);
    out[o++] = enc_char(w >> 12);
    out[o++] = enc_char(w >> 6);
    out[o++] = enc_char(w);
    i += 3;
  }
  size_t rem = n - i;
  if (rem == 1) {
    unsigned w = (unsigned)in[i] << 16;
    out[o++] = enc_char(w >> 18);
    out[o++] = enc_char(w >> 12);
    out[o++] = '=';
    out[o++] = '=';
  } else if (rem == 2) {
    unsigned w = ((unsigned)in[i] << 16) | ((unsigned)in[i + 1] << 8);
    out[o++] = enc_char(w >> 18);
    out[o++] = enc_char(w >> 12);
    out[o++] = enc_char(w >> 6);
    out[o++] = '=';
  }
  return o;
}

/* Decode n base64 characters into out. Returns the number of bytes
 * written, or (size_t)-1 when the input is malformed. */
static size_t b64_decode(const char *in, size_t n, unsigned char *out) {
  if (n % 4 != 0)
    return (size_t)-1;
  size_t o = 0;
  for (size_t i = 0; i < n; i += 4) {
    int last = (i + 4 == n);
    int v[4];
    for (int k = 0; k < 4; k++) {
      if (in[i + k] == '=') {
        if (!last || k < 2 || (k == 2 && in[i + 3] != '='))
          return (size_t)-1;
        v[k] = 0;
      } else {
        int d = dec_value(in[i + k]);
        if (d < 0)
          return (size_t)-1;
        v[k] = (unsigned)d;
      }
    }
    unsigned w = (v[0] << 18) | (v[1] << 12) | (v[2] << 6) | v[3];
    out[o++] = (unsigned char)(w >> 16);
    if (in[i + 2] != '=')
      out[o++] = (unsigned char)(w >> 8);
    if (in[i + 2] != '=' && in[i + 3] != '=')
      out[o++] = (unsigned char)w;
  }
  return o;
}

int main(void) {
  static const char *plain[] = {"",     "f",     "fo",    "foo",
                                "foob", "fooba", "foobar"};
  static const char *want[] = {"",    "Zg==",  "Zm8=",   "Zm9v",
                               "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};
  int nv = (int)(sizeof plain / sizeof plain[0]);
  int ok = 0;
  char enc[256];
  unsigned char dec[256];

  printf("rfc4648 vectors\n");
  for (int i = 0; i < nv; i++) {
    size_t slen = strlen(plain[i]);
    size_t elen = b64_encode((const unsigned char *)plain[i], slen, enc);
    enc[elen] = 0;
    size_t dlen = b64_decode(enc, elen, dec);
    int enc_ok = (strcmp(enc, want[i]) == 0);
    int rt_ok = (dlen == slen) && (memcmp(dec, plain[i], slen) == 0);
    printf("  %-9s -> %-10s enc %s  rt %s\n",
           slen ? plain[i] : "(empty)", elen ? enc : "(empty)",
           enc_ok ? "ok" : "BAD", rt_ok ? "ok" : "BAD");
    if (enc_ok && rt_ok)
      ok++;
  }
  printf("vectors: %d/%d correct\n", ok, nv);

  const char *text = "The quick brown fox jumps over the lazy dog.";
  size_t tlen = strlen(text);
  size_t elen = b64_encode((const unsigned char *)text, tlen, enc);
  enc[elen] = 0;
  size_t dlen = b64_decode(enc, elen, dec);
  int t_ok = (dlen == tlen) && (memcmp(dec, text, tlen) == 0);
  printf("text: %zu bytes -> %zu chars -> %zu bytes, roundtrip %s\n", tlen,
         elen, dlen, t_ok ? "ok" : "BAD");

  /* every prefix of a 40-byte pattern must survive a round trip */
  char pat[41];
  for (int i = 0; i < 40; i++)
    pat[i] = (char)('a' + (i * 7 + i / 3) % 26);
  pat[40] = 0;
  int pref_ok = 0;
  for (int n = 0; n <= 40; n++) {
    size_t e = b64_encode((const unsigned char *)pat, (size_t)n, enc);
    enc[e] = 0;
    size_t d = b64_decode(enc, e, dec);
    if (d == (size_t)n && memcmp(dec, pat, (size_t)n) == 0)
      pref_ok++;
  }
  printf("prefix round trips: %d/41 %s\n", pref_ok,
         pref_ok == 41 ? "ok" : "BAD");

  /* malformed inputs must be rejected */
  const char *bad[] = {"A", "AB", "A===", "AB=C", "Zg==Zm8=", "Zg9vZg=Z"};
  int all_rejected = 1;
  printf("malformed inputs\n");
  for (int i = 0; i < 6; i++) {
    size_t r = b64_decode(bad[i], strlen(bad[i]), dec);
    int rej = (r == (size_t)-1);
    printf("  %-9s rejected %s\n", bad[i], rej ? "yes" : "NO");
    if (!rej)
      all_rejected = 0;
  }

  int all = (ok == nv) && t_ok && (pref_ok == 41) && all_rejected;
  printf("base64: %s\n", all ? "all checks passed" : "FAILURES PRESENT");
  return all ? 0 : 1;
}
