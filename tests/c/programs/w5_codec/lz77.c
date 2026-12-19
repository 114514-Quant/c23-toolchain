// lz77.c -- a small LZ77 compressor over a 255-byte window.
//
// Every token is three bytes: a backward offset (0 marks a literal), a
// match length, and the literal byte that ends the token. The encoder
// greedily picks the longest match inside the window; the decoder
// reproduces the input byte for byte, including overlapping copies
// where the match reaches into the bytes it is still producing.

// FEATURES: lang.prog.data-structures lang.prog.text lang.decl.struct
// FEATURES: lang.expr.bitwise lang.expr.subscript lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

#define WINDOW 255
#define MAXLEN 255

typedef struct {
  unsigned char off;  /* 0 = literal, else 1..255 bytes back */
  unsigned char len;  /* match length, 0 for literals */
  unsigned char next; /* literal byte that ends the token */
} Token;

/* Find the longest match for s[i..] that starts within the window.
 * Returns 1 and fills off/len when a match of length >= 2 exists. */
static int find_match(const unsigned char *s, size_t n, size_t i, size_t *off_out,
                      size_t *len_out) {
  size_t max_len = n - i - 1; /* reserve one byte for the literal */
  if (max_len > MAXLEN)
    max_len = MAXLEN;
  size_t best_len = 0, best_off = 0;
  for (size_t back = 1; back <= WINDOW && back <= i; back++) {
    size_t l = 0;
    while (l < max_len && s[i - back + l] == s[i + l])
      l++;
    if (l > best_len) {
      best_len = l;
      best_off = back;
    }
  }
  if (best_len >= 2) {
    *off_out = best_off;
    *len_out = best_len;
    return 1;
  }
  return 0;
}

static size_t lz77_encode(const unsigned char *s, size_t n, Token *out) {
  size_t t = 0, i = 0;
  while (i < n) {
    size_t off, len;
    if (find_match(s, n, i, &off, &len)) {
      out[t].off = (unsigned char)off;
      out[t].len = (unsigned char)len;
      out[t].next = s[i + len];
      i += len + 1;
    } else {
      out[t].off = 0;
      out[t].len = 0;
      out[t].next = s[i];
      i += 1;
    }
    t++;
  }
  return t;
}

static size_t lz77_decode(const Token *tok, size_t nt, unsigned char *out) {
  size_t p = 0;
  for (size_t t = 0; t < nt; t++) {
    if (tok[t].off > 0) {
      for (size_t k = 0; k < tok[t].len; k++)
        out[p + k] = out[p - tok[t].off + k];
      p += tok[t].len;
    }
    out[p++] = tok[t].next;
  }
  return p;
}

static unsigned xorshift32(unsigned *state) {
  unsigned x = *state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

int main(void) {
  /* token dump for a small, repetitive input */
  const char *small = "banana banana banana";
  size_t sn = strlen(small);
  Token tok[512];
  size_t nt = lz77_encode((const unsigned char *)small, sn, tok);
  printf("tokens for \"%s\" (%zu bytes -> %zu tokens)\n", small, sn, nt);
  for (size_t t = 0; t < nt; t++)
    printf("  %2zu: off %3u len %3u next '%c'\n", t + 1, tok[t].off, tok[t].len,
           tok[t].next);
  unsigned char back[512];
  size_t bn = lz77_decode(tok, nt, back);
  int small_ok = (bn == sn) && (memcmp(back, small, sn) == 0);
  printf("decode: %s\n", small_ok ? "ok" : "BAD");

  /* round trips over larger inputs */
  const char *texts[] = {
      "abcabcabcabcabcabcabcabc",
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
      "The quick brown fox jumps over the lazy dog. "
      "The quick brown fox jumps over the lazy dog.",
      "ababababababababababababababababababababab",
  };
  int total = 6;
  int n_ok = small_ok ? 1 : 0;
  for (int i = 0; i < 4; i++) {
    size_t n = strlen(texts[i]);
    size_t k = lz77_encode((const unsigned char *)texts[i], n, tok);
    size_t m = lz77_decode(tok, k, back);
    int ok = (m == n) && (memcmp(back, texts[i], n) == 0);
    unsigned ratio = (unsigned)(100 * (3 * k) / n);
    printf("input %zu bytes -> %zu tokens (%zu bytes) %u%%  roundtrip %s\n", n,
           k, 3 * k, ratio, ok ? "ok" : "BAD");
    if (ok)
      n_ok++;
  }

  /* pseudo random bytes barely compress; the codec must still agree */
  unsigned char rnd[512];
  unsigned state = 0x12345678u;
  for (int i = 0; i < 512; i++)
    rnd[i] = (unsigned char)(xorshift32(&state) >> 8);
  size_t tokens = lz77_encode(rnd, 512, tok);
  size_t rec = lz77_decode(tok, tokens, back);
  int rnd_ok = (rec == 512) && (memcmp(back, rnd, 512) == 0);
  printf("random 512 bytes -> %zu tokens (%zu bytes) %u%%  roundtrip %s\n",
         tokens, 3 * tokens, (unsigned)(100 * (3 * tokens) / 512),
         rnd_ok ? "ok" : "BAD");
  if (rnd_ok)
    n_ok++;

  int all = (n_ok == total);
  printf("lz77: %d/%d round trips %s\n", n_ok, total,
         all ? "passed" : "FAILED");
  return all ? 0 : 1;
}
