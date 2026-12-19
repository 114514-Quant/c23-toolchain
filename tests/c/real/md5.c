// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift lang.type.unsigned-wrap lang.init.array lang.decl.struct lang.expr.compound-assign
// MD5 message digest (RFC 1321) over published test vectors.
//
// The program computes MD5 for a set of inputs whose digests are fixed by the
// RFC and by an independent reference implementation, prints every digest in
// lowercase hex, and self-checks each one against the expected string.  It
// also exercises incremental update() calls with awkward chunk sizes and the
// padding boundary lengths 55..65 bytes.  Exit status is 0 only when every
// digest matches; any mismatch is reported on stdout and via the exit code.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define MD5_DIGEST 16

typedef struct {
  uint32_t a, b, c, d;   /* chaining variables                */
  uint64_t nbytes;       /* total message length so far       */
  unsigned char buf[64]; /* pending partial block             */
  size_t fill;           /* bytes currently in buf            */
} md5_ctx;

static const uint32_t md5_k[64] = {
  0xd76aa478u, 0xe8c7b756u, 0x242070dbu, 0xc1bdceeeu,
  0xf57c0fafu, 0x4787c62au, 0xa8304613u, 0xfd469501u,
  0x698098d8u, 0x8b44f7afu, 0xffff5bb1u, 0x895cd7beu,
  0x6b901122u, 0xfd987193u, 0xa679438eu, 0x49b40821u,
  0xf61e2562u, 0xc040b340u, 0x265e5a51u, 0xe9b6c7aau,
  0xd62f105du, 0x02441453u, 0xd8a1e681u, 0xe7d3fbc8u,
  0x21e1cde6u, 0xc33707d6u, 0xf4d50d87u, 0x455a14edu,
  0xa9e3e905u, 0xfcefa3f8u,   0x676f02d9u, 0x8d2a4c8au,
  0xfffa3942u, 0x8771f681u, 0x6d9d6122u, 0xfde5380cu,
  0xa4beea44u, 0x4bdecfa9u, 0xf6bb4b60u, 0xbebfbc70u,
  0x289b7ec6u, 0xeaa127fau, 0xd4ef3085u, 0x04881d05u,
  0xd9d4d039u, 0xe6db99e5u, 0x1fa27cf8u, 0xc4ac5665u,
  0xf4292244u, 0x432aff97u, 0xab9423a7u, 0xfc93a039u,
  0x655b59c3u, 0x8f0ccc92u, 0xffeff47du, 0x85845dd1u,
  0x6fa87e4fu, 0xfe2ce6e0u, 0xa3014314u, 0x4e0811a1u,
  0xf7537e82u, 0xbd3af235u, 0x2ad7d2bbu, 0xeb86d391u
};

static const unsigned md5_r[64] = {
  7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
  5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
  4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
  6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

static uint32_t rotl32(uint32_t x, unsigned n) {
  return (x << n) | (x >> (32u - n));
}

static uint32_t load32le(const unsigned char *p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
         ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void md5_init(md5_ctx *c) {
  c->a = 0x67452301u;
  c->b = 0xefcdab89u;
  c->c = 0x98badcfeu;
  c->d = 0x10325476u;
  c->nbytes = 0;
  c->fill = 0;
}

/* core compression function on one 64-byte block */
static void md5_block(md5_ctx *c, const unsigned char *blk) {
  uint32_t m[16];
  uint32_t a = c->a, b = c->b, cc = c->c, d = c->d;
  int i;
  for (i = 0; i < 16; i++)
    m[i] = load32le(blk + 4 * i);
  for (i = 0; i < 64; i++) {
    uint32_t f;
    unsigned g;
    if (i < 16) {
      f = (b & cc) | ((~b) & d);
      g = (unsigned)i;
    } else if (i < 32) {
      f = (d & b) | ((~d) & cc);
      g = (5u * (unsigned)i + 1u) & 15u;
    } else if (i < 48) {
      f = b ^ cc ^ d;
      g = (3u * (unsigned)i + 5u) & 15u;
    } else {
      f = cc ^ (b | (~d));
      g = (7u * (unsigned)i) & 15u;
    }
    {
      uint32_t tmp = d;
      d = cc;
      cc = b;
      b = b + rotl32(a + f + md5_k[i] + m[g], md5_r[i]);
      a = tmp;
    }
  }
  c->a += a;
  c->b += b;
  c->c += cc;
  c->d += d;
}

static void md5_update(md5_ctx *c, const void *data, size_t n) {
  const unsigned char *p = (const unsigned char *)data;
  c->nbytes += n;
  if (c->fill > 0) {
    size_t need = 64 - c->fill;
    size_t take = n < need ? n : need;
    memcpy(c->buf + c->fill, p, take);
    c->fill += take;
    p += take;
    n -= take;
    if (c->fill == 64) {
      md5_block(c, c->buf);
      c->fill = 0;
    }
  }
  while (n >= 64) {
    md5_block(c, p);
    p += 64;
    n -= 64;
  }
  if (n > 0) {
    memcpy(c->buf, p, n);
    c->fill = n;
  }
}

static void md5_final(md5_ctx *c, unsigned char out[MD5_DIGEST]) {
  uint64_t bits = c->nbytes * 8;
  unsigned char tail[8];
  unsigned char pad = 0x80;
  int i;
  md5_update(c, &pad, 1);
  pad = 0;
  while (c->fill != 56)
    md5_update(c, &pad, 1);
  for (i = 0; i < 8; i++)
    tail[i] = (unsigned char)((bits >> (8 * i)) & 0xffu);
  md5_update(c, tail, 8); /* fill becomes 0 again after the final block */
  for (i = 0; i < 4; i++) {
    out[i]      = (unsigned char)((c->a >> (8 * i)) & 0xffu);
    out[4 + i]  = (unsigned char)((c->b >> (8 * i)) & 0xffu);
    out[8 + i]  = (unsigned char)((c->c >> (8 * i)) & 0xffu);
    out[12 + i] = (unsigned char)((c->d >> (8 * i)) & 0xffu);
  }
}

static void digest_hex(const unsigned char *d, char *buf) {
  static const char hx[] = "0123456789abcdef";
  int i;
  for (i = 0; i < MD5_DIGEST; i++) {
    buf[2 * i] = hx[(d[i] >> 4) & 0xf];
    buf[2 * i + 1] = hx[d[i] & 0xf];
  }
  buf[2 * MD5_DIGEST] = 0;
}

static int failures = 0;

/* hash one buffer, print the digest, compare with expect, return 1 on match */
static int check_vector(const char *label, const unsigned char *msg, size_t n,
                        const char *expect) {
  md5_ctx c;
  unsigned char dig[MD5_DIGEST];
  char hex[2 * MD5_DIGEST + 1];
  int ok;
  md5_init(&c);
  md5_update(&c, msg, n);
  md5_final(&c, dig);
  digest_hex(dig, hex);
  ok = strcmp(hex, expect) == 0;
  printf("%-14s %s\n", label, hex);
  if (!ok) {
    printf("  MISMATCH expected %s\n", expect);
    failures++;
  }
  return ok;
}

int main(void) {
  static const struct {
    const char *msg;
    const char *md5;
  } vectors[] = {
    { "", "d41d8cd98f00b204e9800998ecf8427e" },
    { "a", "0cc175b9c0f1b6a831c399e269772661" },
    { "abc", "900150983cd24fb0d6963f7d28e17f72" },
    { "message digest", "f96b697d7cb7938d525a2f31aaf161d0" },
    { "abcdefghijklmnopqrstuvwxyz", "c3fcd3d76192e4007dfb496cca67e13b" },
    { "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789",
      "d174ab98d277d9f5a5611c2c9f419d9f" },
    { "12345678901234567890123456789012345678901234567890123456789012345678901234567890",
      "57edf4a22be3c955ac49da2e2107b67a" },
    { "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
      "8215ef0796a20bcaaae116d3876c664a" }
  };
  size_t i;
  int n_ok = 0, n_all = 0;

  /* 1. the published short vectors */
  printf("== RFC 1321 test vectors ==\n");
  for (i = 0; i < sizeof vectors / sizeof vectors[0]; i++) {
    n_all++;
    if (check_vector(vectors[i].msg, (const unsigned char *)vectors[i].msg,
                     strlen(vectors[i].msg), vectors[i].md5))
      n_ok++;
  }

  /* 2. padding boundary: runs of 'b' around the 56-byte pad offset */
  {
    static const char *boundary_md5[11] = {
      "73979428bc0de15c39d14ae331b35295",
      "b9d955696c7654cd20086bec31670b11",
      "6584e140d549b058be35b208813da484",
      "6dc69401dd0e7abbeb84b0232596fc41",
      "2a89cd52f16d342c8945abb312654545",
      "3cb5465a7e33b90e250e8e24a764e65a",
      "08d48f136c88a2f31956ff0ca2b5f6b6",
      "02ca0e27cd93487ac5f4065f6463a7f0",
      "2270dd76c5ccd0f130993bf395915d06",
      "0b649bcb5a82868817fec9a6e709d233",
      "9462294d920aeb63d0915246367f033e"
    };
    unsigned char buf[80];
    int len;
    printf("== padding boundary (55..65 bytes of 'b') ==\n");
    memset(buf, 'b', sizeof buf);
    for (len = 55; len <= 65; len++) {
      char label[16];
      sprintf(label, "b*%d", len);
      n_all++;
      if (check_vector(label, buf, (size_t)len, boundary_md5[len - 55]))
        n_ok++;
    }
  }

  /* 3. incremental updates: same logical message, awkward chunk sizes */
  {
    /* digest of the 1800-byte repetition, fed through 7-byte updates */
    unsigned char big[1800];
    md5_ctx c;
    unsigned char dig[MD5_DIGEST];
    char hex[2 * MD5_DIGEST + 1];
    size_t off;
    memset(big, 0, sizeof big);
    for (off = 0; off < sizeof big; off++)
      big[off] = (unsigned char)"The quick brown fox jumps over the lazy dog. "[off % 45];
    {
      /* feed in 7-byte chunks to exercise buffering */
      size_t pos = 0;
      md5_init(&c);
      while (pos < sizeof big) {
        size_t take = sizeof big - pos < 7 ? sizeof big - pos : 7;
        md5_update(&c, big + pos, take);
        pos += take;
      }
      md5_final(&c, dig);
    }
    digest_hex(dig, hex);
    printf("== chunked update (7-byte pieces, 1800 bytes) ==\n");
    printf("chunked        %s\n", hex);
    {
      const char *expect = "a0d6e67a315c1e4a521ac7f49e3166cb";
      n_all++;
      if (strcmp(hex, expect) == 0) {
        n_ok++;
      } else {
        printf("  MISMATCH expected %s\n", expect);
        failures++;
      }
    }
    /* one-shot over the same data must agree */
    md5_init(&c);
    md5_update(&c, big, sizeof big);
    md5_final(&c, dig);
    digest_hex(dig, hex);
    printf("one-shot       %s\n", hex);
    n_all++;
    if (strcmp(hex, "a0d6e67a315c1e4a521ac7f49e3166cb") == 0)
      n_ok++;
    else {
      printf("  MISMATCH expected a0d6e67a315c1e4a521ac7f49e3166cb\n");
      failures++;
    }
  }

  /* 4. all 256 byte values 0..255 */
  {
    unsigned char all[256];
    int k;
    for (k = 0; k < 256; k++)
      all[k] = (unsigned char)k;
    n_all++;
    if (check_vector("bytes 0..255", all, 256,
                     "e2c865db4162bed963bfaa9ef6ac18f0"))
      n_ok++;
  }

  printf("== summary: %d/%d vectors ok, %d failures ==\n", n_ok, n_all, failures);
  return failures == 0 ? 0 : 1;
}
