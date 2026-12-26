/* b64codec.c - driver: round-trip vectors and error positions.
 *
 * Runs the base64/hex/RLE codecs over fixed vectors, checks every
 * round trip byte-for-byte, and prints the exact error position for
 * each malformed input.
 */
#include <stdio.h>
#include <string.h>

#include "aux/codec.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.data-structures lang.prog.text lang.std.c11-mode lang.decl.struct lang.decl.enum lang.decl.static-assert lang.expr.pointer-arith lang.stmt.switch lang.func.varargs
// FEATURES-END

// CFLAGS: -std=c11
// FILES: aux/codec.c

static const struct { const char *label, *raw; } kVectors[] = {
    {"empty", ""}, {"1ch", "f"}, {"2ch", "fo"}, {"3ch", "foo"},
    {"4ch", "foob"}, {"5ch", "fooba"}, {"6ch", "foobar"},
    {"prose", "Man is distinguished by his reason"},
    {"binary", "\x01\x02\x03\xfe\xff"},
    {NULL, NULL},
};

static int failures;

static void expect_str(const char *what, const char *got,
                       const char *want) {
  if (strcmp(got, want) == 0) {
    printf("ok   %s = %s\n", what, got);
  } else {
    printf("FAIL %s: got %s want %s\n", what, got, want);
    failures++;
  }
}

static void expect_bytes(const char *what, const unsigned char *got,
                         size_t got_len, const unsigned char *want,
                         size_t want_len) {
  if (got_len == want_len && memcmp(got, want, want_len) == 0) {
    printf("ok   %s (%d bytes)\n", what, (int)got_len);
  } else {
    printf("FAIL %s: got %d bytes want %d\n", what, (int)got_len,
           (int)want_len);
    failures++;
  }
}

static void round_trip_b64(const char *label, const char *text) {
  size_t n = strlen(text);
  char enc[256];
  unsigned char dec[256];
  size_t enc_len = 0, dec_len = 0, err = 0;
  int rc;

  rc = b64_encode((const unsigned char *)text, n, enc, sizeof enc,
                  &enc_len);
  if (rc != CODEC_OK) {
    printf("FAIL encode '%s': rc=%d\n", text, rc);
    failures++;
    return;
  }
  enc[enc_len] = '\0';
  rc = b64_decode(enc, enc_len, dec, sizeof dec, &dec_len, &err);
  if (rc != CODEC_OK) {
    printf("FAIL decode '%s': rc=%d at %d\n", enc, rc, (int)err);
    failures++;
    return;
  }
  expect_bytes(label, dec, dec_len, (const unsigned char *)text, n);
}

_Static_assert(CODEC_OK == 0, "codec codes start at zero");

int main(void) {

  /* Phase 1: RFC 4648 test vectors. */
  {
    static const struct { const char *raw, *enc; } vec[] = {
        {"", ""},
        {"f", "Zg=="},
        {"fo", "Zm8="},
        {"foo", "Zm9v"},
        {"foob", "Zm9vYg=="},
        {"fooba", "Zm9vYmE="},
        {"foobar", "Zm9vYmFy"},
    };
    char enc[64];
    size_t enc_len = 0;
    for (int i = 0; i < 7; i++) {
      int rc = b64_encode((const unsigned char *)vec[i].raw,
                          strlen(vec[i].raw), enc, sizeof enc, &enc_len);
      enc[enc_len] = '\0';
      if (rc != CODEC_OK)
        printf("FAIL vector %d rc=%d\n", i, rc), failures++;
      else
        expect_str(vec[i].raw, enc, vec[i].enc);
    }
  }

  /* Phase 2: round trips, including binary bytes. */
  for (int i = 0; kVectors[i].label; i++)
    round_trip_b64(kVectors[i].label, kVectors[i].raw);

  /* Phase 3: hex codec. */
  {
    unsigned char raw[] = {0x0e, 0xa1, 0xff, 0x00, 0x42};
    char enc[32];
    unsigned char dec[32];
    size_t el = 0, dl = 0, err = 0;
    int rc = hex_encode(raw, sizeof raw, enc, sizeof enc, &el);
    enc[el] = '\0';
    expect_str("hex", enc, "0ea1ff0042");
    rc = hex_decode(enc, el, dec, sizeof dec, &dl, &err);
    expect_bytes("hex round trip", dec, dl, raw, sizeof raw);
    (void)rc;
  }

  /* Phase 4: RLE codec with a long run (split at 255). */
  {
    unsigned char raw[300];
    unsigned char enc[256], dec[320];
    size_t el = 0, dl = 0, err = 0;
    memset(raw, 7, sizeof raw);
    raw[299] = 9;
    int rc = rle_encode(raw, sizeof raw, enc, sizeof enc, &el);
    printf("rle: rc=%d encoded=%d pairs=%d\n", rc, (int)el,
           (int)(el / 2));
    rc = rle_decode(enc, el, dec, sizeof dec, &dl, &err);
    expect_bytes("rle round trip", dec, dl, raw, sizeof raw);
  }

  /* Phase 5: error positions. */
  {
    unsigned char out[64];
    size_t ol = 0, err = 0;
    int rc = b64_decode("Zg=X", 4, out, sizeof out, &ol, &err);
    printf("b64 bad char: rc=%d pos=%d\n", rc, (int)err);
    rc = b64_decode("Zg", 2, out, sizeof out, &ol, &err);
    printf("b64 bad len: rc=%d pos=%d\n", rc, (int)err);
    rc = b64_decode("Z===Zg==", 8, out, sizeof out, &ol, &err);
    printf("b64 bad pad: rc=%d pos=%d\n", rc, (int)err);
    rc = b64_decode("ZZ", 2, out, sizeof out, &ol, &err);
    printf("b64 truncated: rc=%d pos=%d\n", rc, (int)err);
    rc = hex_decode("0G", 2, out, sizeof out, &ol, &err);
    printf("hex bad char: rc=%d pos=%d\n", rc, (int)err);
    rc = hex_decode("0", 1, out, sizeof out, &ol, &err);
    printf("hex bad len: rc=%d pos=%d\n", rc, (int)err);
    {
      unsigned char rle[2] = {0, 5};
      rc = rle_decode(rle, 2, out, sizeof out, &ol, &err);
      printf("rle zero run: rc=%d pos=%d\n", rc, (int)err);
    }
  }

  printf("failures=%d\n", failures);
  return failures == 0 ? 0 : 1;
}
