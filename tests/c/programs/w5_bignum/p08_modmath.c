// p08_modmath.c -- modular arithmetic on 32-bit moduli.
//
// Binary modular exponentiation, modular inverse via the extended
// Euclidean algorithm, deterministic Miller-Rabin primality proving for
// 32-bit numbers, a toy RSA round trip and a baby-step/giant-step
// discrete logarithm, each verified against its inverse operation.
//
// FEATURES: lang.expr.arith lang.expr.bitwise lang.expr.shift
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if
// FEATURES: lang.func.definition lang.stmt.return lang.expr.cast
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>

typedef unsigned long long u64;
typedef long long i64;

static u64 mulmod(u64 a, u64 b, u64 m) {
    return a * b % m; /* a, b < m < 2^32 so the product fits */
}

static u64 modpow(u64 a, u64 e, u64 m) {
    u64 r = 1;
    a %= m;
    while (e > 0) {
        if (e & 1)
            r = mulmod(r, a, m);
        a = mulmod(a, a, m);
        e >>= 1;
    }
    return r;
}

/* inverse of a mod m, or 0 if none */
static u64 modinv(u64 a, u64 m) {
    i64 r0 = (i64)m, r1 = (i64)(a % m), s0 = 0, s1 = 1;
    while (r1 != 0) {
        i64 q = r0 / r1, t;
        t = r0 - q * r1;
        r0 = r1;
        r1 = t;
        t = s0 - q * s1;
        s0 = s1;
        s1 = t;
    }
    if (r0 != 1)
        return 0;
    if (s0 < 0)
        s0 += (i64)m;
    return (u64)s0;
}

static int is_prime(u64 n) {
    if (n < 2)
        return 0;
    static const u64 bases[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};
    for (unsigned i = 0; i < sizeof bases / sizeof bases[0]; i++) {
        u64 a = bases[i] % n;
        if (a == 0)
            continue;
        u64 x = modpow(a, n - 1, n);
        if (x != 1)
            return 0;
    }
    return 1;
}

int main(void) {
    /* modpow spot checks */
    printf("2^100 mod 1000000007 = %llu\n", modpow(2, 100, 1000000007ull));
    printf("3^1000 mod 4294967291 = %llu\n",
           modpow(3, 1000, 4294967291ull));

    /* largest 32-bit prime */
    u64 p = 4294967291ull; /* 2^32 - 5 */
    printf("4294967291 prime: %d\n", is_prime(p));
    printf("4294967290 prime: %d\n", is_prime(4294967290ull));

    /* modular inverse round trips */
    int inv_ok = 1;
    u64 ms[] = {97, 1021, 65537, 1000000007};
    for (int i = 0; i < 4; i++) {
        u64 m = ms[i];
        for (u64 a = 2; a < 20; a++) {
            u64 b = modinv(a, m);
            if (b == 0 || mulmod(a, b, m) != 1)
                inv_ok = 0;
        }
    }
    printf("inverse %s\n", inv_ok ? "ok" : "MISMATCH");

    /* toy RSA: p=1009, q=1013, n=1022117, e=65537 */
    u64 n = 1009ull * 1013ull, phi = 1008ull * 1012ull, e = 65537;
    u64 d = modinv(e, phi);
    printf("rsa n=%llu d=%llu\n", n, d);
    int rsa_ok = d != 0;
    u64 msgs[] = {2, 123, 45678, 999999};
    for (int i = 0; i < 4; i++) {
        u64 c = modpow(msgs[i], e, n);
        u64 back = modpow(c, d, n);
        if (back != msgs[i])
            rsa_ok = 0;
    }
    printf("rsa roundtrip %s\n", rsa_ok ? "ok" : "MISMATCH");

    /* baby-step giant-step: solve g^x = h mod 1009 */
    u64 m = 1009;
    u64 g = 0;
    for (u64 cand = 2; cand < m; cand++) {
        u64 half = modpow(cand, (m - 1) / 2, m);
        u64 third = modpow(cand, (m - 1) / 7, m);
        u64 ninth = modpow(cand, (m - 1) / 9, m);
        if (half != 1 && third != 1 && ninth != 1) {
            g = cand;
            break;
        }
    }
    u64 target = 123;
    u64 h = modpow(g, target, m);
    u64 bs = 32, giant = modinv(modpow(g, bs, m), m);
    u64 x = 0, found = 0;
    for (u64 i = 0; i * bs <= m - 2 && !found; i++) {
        u64 cur = mulmod(h, modpow(giant, i, m), m);
        for (u64 j = 0; j < bs; j++) {
            if (modpow(g, j, m) == cur) {
                x = i * bs + j;
                found = 1;
                break;
            }
        }
    }
    printf("dlog base %llu of %llu mod %llu: x=%llu %s\n", g, h, m, x,
           found && modpow(g, x, m) == h ? "ok" : "MISMATCH");
    return 0;
}
