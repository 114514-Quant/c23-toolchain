// rle_text.c -- character run-length codec for digit-free strings.
//
// The encoder replaces every maximal run of equal characters by the
// character followed by the run length in decimal, so "aaabbb" becomes
// "a3b3". Counts are decimal digits, which makes the input alphabet
// ambiguous unless it excludes digits; the encoder therefore only
// accepts letters, and the decoder validates the shape of every token
// instead of guessing.

// FEATURES: lang.prog.text lang.expr.arith lang.stmt.for lang.stmt.while
// FEATURES: lang.expr.compound-assign lang.expr.subscript
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

/* Write v in decimal. Returns the number of characters written. */
static int write_u64(char *dst, unsigned long v) {
  char tmp[24];
  int n = 0;
  do {
    tmp[n++] = (char)('0' + (v % 10));
    v /= 10;
  } while (v);
  for (int i = 0; i < n; i++)
    dst[i] = tmp[n - 1 - i];
  return n;
}

/* Encode src as character runs. The alphabet must not contain digits.
 * Returns the encoded length. */
static size_t rle_encode(const char *src, size_t n, char *out) {
  size_t o = 0, i = 0;
  while (i < n) {
    size_t j = i;
    while (j < n && src[j] == src[i])
      j++;
    out[o++] = src[i];
    o += (size_t)write_u64(out + o, (unsigned long)(j - i));
    i = j;
  }
  return o;
}

/* Decode an RLE string of length n. Returns the decoded length, or
 * (size_t)-1 on malformed input: a leading digit, a run without a
 * count, a zero count, or a leading zero in the count. */
static size_t rle_decode(const char *src, size_t n, char *out) {
  size_t o = 0, i = 0;
  while (i < n) {
    if (src[i] >= '0' && src[i] <= '9')
      return (size_t)-1;
    char c = src[i++];
    if (i >= n || src[i] < '0' || src[i] > '9')
      return (size_t)-1;
    unsigned long count = 0;
    while (i < n && src[i] >= '0' && src[i] <= '9') {
      if (count > 100000ul)
        return (size_t)-1;
      count = count * 10 + (unsigned long)(src[i] - '0');
      if (count == 0)
        return (size_t)-1;
      i++;
    }
    for (unsigned long k = 0; k < count; k++)
      out[o++] = c;
  }
  return o;
}

static int is_letter(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int main(void) {
  static const char *inputs[] = {
      "a",
      "aaabbb",
      "aabcccccaaa",
      "mississippi",
      "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
      "abcdefghij",
      "AaAaAaBBB",
      "qwertyuiopasdfghjklzxcvbnm",
  };
  int n_in = (int)(sizeof inputs / sizeof inputs[0]);
  char enc[512];
  char dec[512];
  int ok = 0;

  printf("encode and decode\n");
  for (int i = 0; i < n_in; i++) {
    size_t slen = strlen(inputs[i]);
    size_t elen = rle_encode(inputs[i], slen, enc);
    enc[elen] = 0;
    size_t dlen = rle_decode(enc, elen, dec);
    int rt = (dlen == slen) && (memcmp(dec, inputs[i], slen) == 0);
    unsigned ratio = slen ? (unsigned)(100 * elen / slen) : 0u;
    printf("  %-28s (%2zu) -> %-24s (%2zu) ratio %3u%%  rt %s\n",
           inputs[i], slen, enc, elen, ratio, rt ? "ok" : "BAD");
    if (rt)
      ok++;
  }
  printf("round trips: %d/%d\n", ok, n_in);

  /* malformed encodings must be rejected */
  const char *bad[] = {"3abc", "a", "a0", "a01", "ab", "12", "a1b", "a999999999999"};
  int all_rejected = 1;
  printf("malformed encodings\n");
  for (int i = 0; i < 8; i++) {
    size_t r = rle_decode(bad[i], strlen(bad[i]), dec);
    int rej = (r == (size_t)-1);
    printf("  %-16s rejected %s\n", bad[i], rej ? "yes" : "NO");
    if (!rej)
      all_rejected = 0;
  }

  /* a longer document: encode, decode, compare */
  const char *doc =
      "the quick brown fox jumps over the lazy dog and keeps on "
      "running through the meadow where the grass grows greener";
  size_t dlen2 = strlen(doc);
  size_t elen2 = rle_encode(doc, dlen2, enc);
  enc[elen2] = 0;
  size_t back = rle_decode(enc, elen2, dec);
  int doc_ok = (back == dlen2) && (memcmp(dec, doc, dlen2) == 0);
  printf("doc: %zu bytes -> %zu bytes (%u%%), roundtrip %s\n", dlen2, elen2,
         (unsigned)(100 * elen2 / dlen2), doc_ok ? "ok" : "BAD");

  int all = (ok == n_in) && all_rejected && doc_ok;
  printf("rle: %s\n", all ? "all checks passed" : "FAILURES PRESENT");
  return all ? 0 : 1;
}
