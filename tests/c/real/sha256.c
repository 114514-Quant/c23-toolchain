// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift lang.type.unsigned-wrap lang.init.array lang.decl.struct lang.expr.compound-assign
// SHA-256 (FIPS 180-4) over published test vectors.
//
// The program computes SHA-256 for inputs whose digests are fixed by FIPS
// 180-4 and by an independent reference implementation, prints every digest
// in lowercase hex, and self-checks each one against the expected string.
// It exercises incremental update() calls with awkward chunk sizes, the
// padding boundary lengths 55..65 bytes, and the FIPS "one million a" stress
// vector.  Exit status is 0 only when every digest matches.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define SHA256_DIGEST 32

typedef struct {
  uint32_t h[8];         /* chaining variables                */
  uint64_t nbytes;       /* total message length so far       */
  unsigned char buf[64]; /* pending partial block             */
  size_t fill;           /* bytes currently in buf            */
} sha256_ctx;

static const uint32_t sha256_k[64] = {
  0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
  0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
  0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
  0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
  0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
  0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
  0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
  0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
  0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
  0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
  0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
  0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
  0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
  0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
  0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
  0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static uint32_t rotr32(uint32_t x, unsigned n) {
  return (x >> n) | (x << (32u - n));
}

static uint32_t load32be(const unsigned char *p) {
  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static void sha256_init(sha256_ctx *c) {
  c->h[0] = 0x6a09e667u;
  c->h[1] = 0xbb67ae85u;
  c->h[2] = 0x3c6ef372u;
  c->h[3] = 0xa54ff53au;
  c->h[4] = 0x510e527fu;
  c->h[5] = 0x9b05688cu;
  c->h[6] = 0x1f83d9abu;
  c->h[7] = 0x5be0cd19u;
  c->nbytes = 0;
  c->fill = 0;
}

/* core compression function on one 64-byte block */
static void sha256_block(sha256_ctx *c, const unsigned char *blk) {
  uint32_t w[64];
  uint32_t a, b, cc, d, e, f, g, hh;
  int i;
  for (i = 0; i < 16; i++)
    w[i] = load32be(blk + 4 * i);
  for (i = 16; i < 64; i++) {
    uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  a = c->h[0]; b = c->h[1]; cc = c->h[2]; d = c->h[3];
  e = c->h[4]; f = c->h[5]; g = c->h[6]; hh = c->h[7];
  for (i = 0; i < 64; i++) {
    uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
    uint32_t ch = (e & f) ^ ((~e) & g);
    uint32_t t1 = hh + S1 + ch + sha256_k[i] + w[i];
    uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
    uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
    uint32_t t2 = S0 + maj;
    hh = g;
    g = f;
    f = e;
    e = d + t1;
    d = cc;
    cc = b;
    b = a;
    a = t1 + t2;
  }
  c->h[0] += a;
  c->h[1] += b;
  c->h[2] += cc;
  c->h[3] += d;
  c->h[4] += e;
  c->h[5] += f;
  c->h[6] += g;
  c->h[7] += hh;
}

static void sha256_update(sha256_ctx *c, const void *data, size_t n) {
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
      sha256_block(c, c->buf);
      c->fill = 0;
    }
  }
  while (n >= 64) {
    sha256_block(c, p);
    p += 64;
    n -= 64;
  }
  if (n > 0) {
    memcpy(c->buf, p, n);
    c->fill = n;
  }
}

static void sha256_final(sha256_ctx *c, unsigned char out[SHA256_DIGEST]) {
  uint64_t bits = c->nbytes * 8;
  unsigned char tail[8];
  unsigned char pad = 0x80;
  int i;
  sha256_update(c, &pad, 1);
  pad = 0;
  while (c->fill != 56)
    sha256_update(c, &pad, 1);
  for (i = 0; i < 8; i++)
    tail[i] = (unsigned char)((bits >> (56 - 8 * i)) & 0xffu);
  sha256_update(c, tail, 8);
  for (i = 0; i < 8; i++) {
    out[4 * i]     = (unsigned char)((c->h[i] >> 24) & 0xffu);
    out[4 * i + 1] = (unsigned char)((c->h[i] >> 16) & 0xffu);
    out[4 * i + 2] = (unsigned char)((c->h[i] >> 8) & 0xffu);
    out[4 * i + 3] = (unsigned char)(c->h[i] & 0xffu);
  }
}

static void digest_hex(const unsigned char *d, char *buf) {
  static const char hx[] = "0123456789abcdef";
  int i;
  for (i = 0; i < SHA256_DIGEST; i++) {
    buf[2 * i] = hx[(d[i] >> 4) & 0xf];
    buf[2 * i + 1] = hx[d[i] & 0xf];
  }
  buf[2 * SHA256_DIGEST] = 0;
}

static int failures = 0;

/* hash one buffer, print the digest, compare with expect, return 1 on match */
static int check_vector(const char *label, const unsigned char *msg, size_t n,
                        const char *expect) {
  sha256_ctx c;
  unsigned char dig[SHA256_DIGEST];
  char hex[2 * SHA256_DIGEST + 1];
  int ok;
  sha256_init(&c);
  sha256_update(&c, msg, n);
  sha256_final(&c, dig);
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
    const char *sha;
  } vectors[] = {
    { "", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" },
    { "abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" },
    { "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1" },
    { "message digest",
      "f7846f55cf23e14eebeab5b4e1550cad5b509e3348fbc4efa3a1413d393cb650" },
    { "abcdefghijklmnopqrstuvwxyz",
      "71c480df93d6ae2f1efad1447c66c9525e316218cf51fc8d9ed832f2daf18b73" },
    { "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789",
      "db4bfcbd4da0cd85a60c3c37d3fbd8805c77f15fc6b1fdfe614ee0a7c8fdb4c0" },
    { "12345678901234567890123456789012345678901234567890123456789012345678901234567890",
      "f371bc4a311f2b009eef952dd83ca80e2b60026c8e935592d0f9c308453c813e" }
  };
  size_t i;
  int n_ok = 0, n_all = 0;

  /* 1. the published short vectors */
  printf("== FIPS 180-4 test vectors ==\n");
  for (i = 0; i < sizeof vectors / sizeof vectors[0]; i++) {
    n_all++;
    if (check_vector(vectors[i].msg, (const unsigned char *)vectors[i].msg,
                     strlen(vectors[i].msg), vectors[i].sha))
      n_ok++;
  }

  /* 2. padding boundary: runs of 'b' around the 56-byte pad offset */
  {
    static const char *boundary_sha[11] = {
      "eb2c86e932179f4ba13fe8715a26124b77d6bad290b9b4c1cc140cf633300c19",
      "a5fc6e203a4c2b657d0d153885932414b2ffc6a93f0f8bf8b3183315e5a7212c",
      "2dd0a6d14520f410e18bd2f443f0ff2e7389dfaf9242bb9257730fc190e8085d",
      "afbf43935952535a871038fae2f801bcd12243a1e692d0027dc7ba24dd820191",
      "793594471f7f3a6d6aeb73418ae019ea2dba4c11fe79d911037b97d00e3ce97a",
      "bbeb514bf12fdef276e7fde1f3cadc8fd1ec8ec070d893bd98f5d1b383de66cf",
      "1515258a117fd7e450714602c660547ab9251e64ff246a09c4724e658c6f8180",
      "1ce8798963573a16c4f902e4d5bb7c481cd546371216e93c4e64fe4f6c8cc7b0",
      "94e419fabac7f930810f9636354042f8c1426d2f834d4ab65c93dc1e69326b13",
      "a0fab1377f49a759b57f63318262ebe89fabfc990e8e93ceac2984561482b9d4",
      "74b128f30cf83de43ddf4aafc40c7b50a7443d3c73a89a7cfca17e15e43d51ab"
    };
    unsigned char buf[80];
    int len;
    printf("== padding boundary (55..65 bytes of 'b') ==\n");
    memset(buf, 'b', sizeof buf);
    for (len = 55; len <= 65; len++) {
      char label[16];
      sprintf(label, "b*%d", len);
      n_all++;
      if (check_vector(label, buf, (size_t)len, boundary_sha[len - 55]))
        n_ok++;
    }
  }

  /* 3. incremental updates: 1800-byte text fed in 7-byte pieces */
  {
    unsigned char big[1800];
    sha256_ctx c;
    unsigned char dig[SHA256_DIGEST];
    char hex[2 * SHA256_DIGEST + 1];
    size_t off, pos;
    memset(big, 0, sizeof big);
    for (off = 0; off < sizeof big; off++)
      big[off] = (unsigned char)"The quick brown fox jumps over the lazy dog. "[off % 45];
    pos = 0;
    sha256_init(&c);
    while (pos < sizeof big) {
      size_t take = sizeof big - pos < 7 ? sizeof big - pos : 7;
      sha256_update(&c, big + pos, take);
      pos += take;
    }
    sha256_final(&c, dig);
    digest_hex(dig, hex);
    printf("== chunked update (7-byte pieces, 1800 bytes) ==\n");
    printf("chunked        %s\n", hex);
    n_all++;
    if (strcmp(hex, "4a26bca315603e8ba47688af0b94f8061a871ca95fcb3c0358fa6a357123d741") == 0)
      n_ok++;
    else {
      printf("  MISMATCH expected 4a26bca315603e8ba47688af0b94f8061a871ca95fcb3c0358fa6a357123d741\n");
      failures++;
    }
    /* one-shot over the same data must agree */
    sha256_init(&c);
    sha256_update(&c, big, sizeof big);
    sha256_final(&c, dig);
    digest_hex(dig, hex);
    printf("one-shot       %s\n", hex);
    n_all++;
    if (strcmp(hex, "4a26bca315603e8ba47688af0b94f8061a871ca95fcb3c0358fa6a357123d741") == 0)
      n_ok++;
    else {
      printf("  MISMATCH expected 4a26bca315603e8ba47688af0b94f8061a871ca95fcb3c0358fa6a357123d741\n");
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
                     "40aff2e9d2d8922e47afd4648e6967497158785fbd1da870e7110266bf944880"))
      n_ok++;
  }

  /* 5. FIPS stress vector: one million 'a' characters */
  {
    sha256_ctx c;
    unsigned char dig[SHA256_DIGEST];
    char hex[2 * SHA256_DIGEST + 1];
    unsigned char block[64];
    int rep;
    sha256_init(&c);
    memset(block, 'a', sizeof block);
    for (rep = 0; rep < 15625; rep++)
      sha256_update(&c, block, sizeof block);
    sha256_final(&c, dig);
    digest_hex(dig, hex);
    printf("== FIPS stress vector ==\n");
    printf("a*1000000      %s\n", hex);
    n_all++;
    if (strcmp(hex, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0") == 0)
      n_ok++;
    else {
      printf("  MISMATCH expected cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0\n");
      failures++;
    }
  }

  printf("== summary: %d/%d vectors ok, %d failures ==\n", n_ok, n_all, failures);
  return failures == 0 ? 0 : 1;
}
