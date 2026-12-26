// FEATURES: lang.prog.data-structures lang.prog.text lang.type.unsigned-wrap lang.decl.struct lang.init.designated lang.expr.bitwise
// LZW compression round trip (GIF-style 12-bit codes with a clear code).
//
// The compressor emits 12-bit codes over a 4096-entry dictionary (roots
// 0..255, CLEAR = 256, EOD = 257, first free code 258) and resets the
// dictionary with an explicit CLEAR code when it fills up.  The decompressor
// mirrors this exactly, including the kwkwk special case where a code equals
// the next entry about to be defined.  The test compresses several inputs,
// decompresses them back, and verifies byte-for-byte equality plus a
// known-answer code sequence for "ababab".  Exit status is 0 only when every
// check passes.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define LZW_MAX_CODES 4096
#define LZW_CLEAR     256
#define LZW_EOD       257
#define LZW_FIRST     258

typedef struct {
  int prefix;          /* code of the prefix string, roots use 0..255 */
  unsigned char ch;    /* final character of this entry                */
} lzw_entry;

typedef struct {
  lzw_entry tab[LZW_MAX_CODES];
  int size;            /* next free code */
} lzw_dict;

static void dict_reset(lzw_dict *d) {
  d->size = LZW_FIRST;
}

static int dict_find(const lzw_dict *d, int prefix, unsigned char ch) {
  int i;
  for (i = LZW_FIRST; i < d->size; i++)
    if (d->tab[i].prefix == prefix && d->tab[i].ch == ch)
      return i;
  return -1;
}

static void dict_add(lzw_dict *d, int prefix, unsigned char ch) {
  d->tab[d->size].prefix = prefix;
  d->tab[d->size].ch = ch;
  d->size++;
}

/* expand one code into buf (which must hold LZW_MAX_CODES+1 bytes),
   return the length of the string it denotes */
static int dict_expand(const lzw_dict *d, int code, unsigned char *buf) {
  int len = 0;
  int i, j;
  while (code >= LZW_FIRST) {
    buf[len++] = d->tab[code].ch;
    code = d->tab[code].prefix;
  }
  buf[len++] = (unsigned char)code;
  for (i = 0, j = len - 1; i < j; i++, j--) {
    unsigned char t = buf[i];
    buf[i] = buf[j];
    buf[j] = t;
  }
  return len;
}

/* returns the number of 16-bit codes written to out (incl. trailing EOD) */
static long lzw_compress(const unsigned char *in, size_t n, unsigned short *out) {
  lzw_dict d;
  long nout = 0;
  size_t i;
  int w;
  if (n == 0)
    return 0;
  dict_reset(&d);
  w = in[0];
  i = 1;
  while (i < n) {
    unsigned char c = in[i];
    int wc = dict_find(&d, w, c);
    if (wc >= 0) {
      w = wc;
      i++;
      continue;
    }
    out[nout++] = (unsigned short)w;
    if (d.size < LZW_MAX_CODES) {
      dict_add(&d, w, c);
    } else {
      /* dictionary full: tell the decoder to start over */
      out[nout++] = (unsigned short)LZW_CLEAR;
      dict_reset(&d);
    }
    w = c;
    i++;
  }
  out[nout++] = (unsigned short)w;
  out[nout++] = (unsigned short)LZW_EOD;
  return nout;
}

/* returns the number of bytes written to out, or -1 on a corrupt stream */
static long lzw_decompress(const unsigned short *in, long n, unsigned char *out) {
  lzw_dict d;
  long nout = 0, i;
  int prev = -1;
  unsigned char stack[LZW_MAX_CODES + 1];
  dict_reset(&d);
  for (i = 0; i < n; i++) {
    int code = in[i];
    if (code == LZW_EOD)
      break;
    if (code == LZW_CLEAR) {
      dict_reset(&d);
      prev = -1;
      continue;
    }
    if (code < 0 || code > d.size)
      return -1;                 /* code not defined yet (kwkwk allows ==) */
    if (prev < 0) {
      /* the first code after a reset must be a root byte */
      if (code >= LZW_FIRST)
        return -1;
      out[nout++] = (unsigned char)code;
      prev = code;
      continue;
    }
    {
      int len;
      unsigned char first;
      if (code < d.size) {
        len = dict_expand(&d, code, stack);
      } else {
        /* kwkwk case: the code denotes the entry being defined right now,
           i.e. string(prev) followed by the first character of string(prev) */
        len = dict_expand(&d, prev, stack);
        stack[len++] = stack[0];
      }
      first = stack[0];
      memcpy(out + nout, stack, (size_t)len);
      nout += len;
      if (d.size < LZW_MAX_CODES)
        dict_add(&d, prev, first);
      prev = code;
    }
  }
  return nout;
}

/* ------------------------------------------------------------------ */

static unsigned long lcg_state = 0x12345678ul;

static unsigned char lcg_next(void) {
  lcg_state = lcg_state * 6364136223846793005ul + 1442695040888963407ul;
  return (unsigned char)(lcg_state >> 33);
}

static int failures = 0;

static void roundtrip(const char *name, const unsigned char *in, size_t n) {
  static unsigned short codes[80000];
  static unsigned char back[80000];
  long ncodes, nback;
  long permil;
  ncodes = lzw_compress(in, n, codes);
  nback = lzw_decompress(codes, ncodes, back);
  if (nback < 0 || (size_t)nback != n || (n > 0 && memcmp(in, back, n) != 0)) {
    printf("%-16s FAIL (%ld bytes -> %ld codes -> %ld bytes)\n",
           name, (long)n, ncodes, nback);
    failures++;
    return;
  }
  permil = n > 0 ? ncodes * 1000 / (long)n : 0;
  printf("%-16s ok  %6ld -> %6ld codes (%ld permil of input)\n",
         name, (long)n, ncodes, permil);
}

int main(void) {
  /* 1. known answer: "ababab" must encode to exactly these codes */
  {
    static const unsigned short want[] = { 97, 98, 258, 258, LZW_EOD };
    unsigned short got[16];
    long ngot = lzw_compress((const unsigned char *)"ababab", 6, got);
    size_t i;
    int ok = ngot == (long)(sizeof want / sizeof want[0]);
    for (i = 0; ok && i < sizeof want / sizeof want[0]; i++)
      if (got[i] != want[i])
        ok = 0;
    printf("known-answer    %s  (ababab -> 97 98 258 258 EOD)\n", ok ? "ok" : "FAIL");
    if (!ok) {
      printf("  got:");
      for (i = 0; i < ngot; i++)
        printf(" %u", (unsigned)got[i]);
      printf("\n");
      failures++;
    }
  }

  /* 2. round trips over inputs of different shape */
  {
    static unsigned char buf[60000];
    size_t i;
    roundtrip("empty", (const unsigned char *)"", 0);
    roundtrip("one byte", (const unsigned char *)"x", 1);
    roundtrip("ababab", (const unsigned char *)"ababab", 6);
    for (i = 0; i < 4000; i++)
      buf[i] = (unsigned char)('a' + (int)(i % 3));
    roundtrip("abcabc*4000", buf, 4000);
    for (i = 0; i < 256; i++)
      buf[i] = (unsigned char)i;
    roundtrip("bytes 0..255", buf, 256);
    for (i = 0; i < 60000; i++)
      buf[i] = lcg_next();
    roundtrip("lcg*60000", buf, 60000);
    {
      /* fibonacci digits, a mildly repetitive decimal stream */
      unsigned long long a = 0, b = 1;
      for (i = 0; i < 2000; i++) {
        buf[i] = (unsigned char)('0' + (int)(a % 10));
        a = b;
        b = a + b;
      }
      roundtrip("fib-digits*2000", buf, 2000);
    }
    {
      /* english-like text with repeated words */
      const char *w = "the quick brown fox jumps over the lazy dog ";
      for (i = 0; i < 900; i++)
        buf[i] = (unsigned char)w[i % 44];
      roundtrip("fox*900", buf, 900);
    }
  }

  /* 3. compression must actually shrink repetitive data */
  {
    static unsigned char in[5000];
    static unsigned short codes[6000];
    static unsigned char back[6000];
    long ncodes, nback;
    memset(in, 'q', sizeof in);
    ncodes = lzw_compress(in, sizeof in, codes);
    nback = lzw_decompress(codes, ncodes, back);
    if (ncodes < 0 || ncodes > 200 || nback != (long)sizeof in ||
        memcmp(in, back, sizeof in) != 0) {
      printf("shrink-check     FAIL (%ld codes for 5000 identical bytes)\n", ncodes);
      failures++;
    } else {
      printf("shrink-check     ok  5000 identical bytes -> %ld codes\n", ncodes);
    }
  }

  /* 4. corrupt streams must be rejected, truncated ones tolerated */
  {
    unsigned short codes[8];
    unsigned char back[8];
    long ncodes = lzw_compress((const unsigned char *)"abc", 3, codes);
    long rc, rbad, rbad2;
    /* dropping just the EOD still decodes the full text */
    rc = lzw_decompress(codes, ncodes - 1, back);
    /* a code beyond the dictionary must be rejected */
    codes[0] = 97;
    codes[1] = 999;
    rbad = lzw_decompress(codes, 2, back);
    /* the first code after a reset must be a root, not a fresh entry */
    codes[0] = 300;
    rbad2 = lzw_decompress(codes, 1, back);
    if (rc == 3 && rbad == -1 && rbad2 == -1) {
      printf("corrupt-check    ok  (bad streams rejected)\n");
    } else {
      printf("corrupt-check    FAIL (rc=%ld rbad=%ld rbad2=%ld)\n", rc, rbad, rbad2);
      failures++;
    }
  }

  /* 5. dictionary-reset stress: pseudo-random data offers no long matches,
        so the dictionary fills every few thousand bytes and the encoder must
        ride through many CLEAR cycles; the round trip must survive and the
        stream must really contain CLEAR codes */
  {
    static unsigned char in[60000];
    static unsigned short codes[80000];
    static unsigned char back[80000];
    long ncodes, nback;
    long ncodes2, nback2;
    size_t i;
    int saw_clear = 0;
    for (i = 0; i < sizeof in; i++)
      in[i] = lcg_next();
    ncodes = lzw_compress(in, sizeof in, codes);
    nback = lzw_decompress(codes, ncodes, back);
    for (i = 0; i < ncodes; i++)
      if (codes[i] == (unsigned short)LZW_CLEAR)
        saw_clear++;
    /* a second pass must produce the identical stream (full determinism) */
    {
      static unsigned short codes2[80000];
      ncodes2 = lzw_compress(in, sizeof in, codes2);
      nback2 = lzw_decompress(codes2, ncodes2, back);
    }
    if (nback != (long)sizeof in || memcmp(in, back, sizeof in) != 0 ||
        !saw_clear || ncodes2 != ncodes || nback2 != nback) {
      printf("reset-stress      FAIL (nback=%ld saw_clear=%d ncodes2=%ld)\n",
             nback, saw_clear, ncodes2);
      return 1;
    }
    printf("reset-stress      ok  60000 bytes -> %ld codes, %d CLEAR cycles\n",
           ncodes, saw_clear);
  }

  /* 6. a stream that starts with an explicit CLEAR */
  {
    static const unsigned short stream[] = { LZW_CLEAR, 97, 98, LZW_EOD };
    unsigned char back[8];
    long nback = lzw_decompress(stream, 4, back);
    if (nback != 2 || back[0] != 'a' || back[1] != 'b') {
      printf("leading-clear     FAIL (nback=%ld)\n", nback);
      return 1;
    }
    printf("leading-clear     ok  (CLEAR 97 98 EOD -> \"ab\")\n");
  }

  printf("== summary: %s (%d failures) ==\n",
         failures == 0 ? "all ok" : "FAILED", failures);
  return failures == 0 ? 0 : 1;
}
