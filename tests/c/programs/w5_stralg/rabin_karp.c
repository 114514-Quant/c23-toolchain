// FEATURES: lang.prog.sort lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.expr.subscript
// FEATURES: lang.expr.cast lang.decl.array-declarator lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* Rabin-Karp rolling-hash search: all occurrences of three patterns in a
 * fixed text plus generated filler, every hash hit verified by direct
 * comparison, match counts cross-checked with naive scanning, and a
 * collision counter to show verification matters. */
#include <stdio.h>
#include <string.h>

#define MOD 1000000007ULL
#define BASE 256ULL

static unsigned long long pw(int n) {
  unsigned long long b = 1, a = BASE % MOD;
  while (n) {
    if (n & 1) b = b * a % MOD;
    a = a * a % MOD;
    n >>= 1;
  }
  return b;
}

static unsigned long long nextr(void) {
  static unsigned long long st = 0xDEADBEEFCAFEF00DULL;
  st = st * 6364136223846793005ULL + 1442695040888963407ULL;
  return st >> 33;
}

int main(void) {
  const char *base = "abracadabra abracadabra shazam abracadabra";
  char text[256];
  int n = 0, i, j, ok = 1;
  const char *pats[] = {"abra", "cad", "shazam", "zz"};
  int np = 4;
  for (i = 0; base[i]; i++) text[n++] = base[i];
  for (j = 0; j < 40; j++) {
    text[n++] = (char)('a' + (int)(nextr() % 6u));
    if (j % 5 == 2) {
      text[n++] = 'a';
      text[n++] = 'b';
      text[n++] = 'r';
      text[n++] = 'a';
    }
  }
  text[n] = '\0';
  printf("n=%d text=%s\n", n, text);

  {
    int collisions = 0;
    for (i = 0; i < np; i++) {
      const char *pat = pats[i];
      int m = (int)strlen(pat), count = 0, first = -1;
      unsigned long long hp = 0, ht = 0, high;
      if (m <= n) {
        high = pw(m - 1);
        for (j = 0; j < m; j++) {
          hp = (hp * BASE + (unsigned long long)(unsigned char)pat[j]) % MOD;
          ht = (ht * BASE + (unsigned long long)(unsigned char)text[j]) % MOD;
        }
        for (j = 0;; j++) {
          if (ht == hp) {
            int match = 1, k;
            for (k = 0; k < m; k++)
              if (text[j + k] != pat[k]) {
                match = 0;
                break;
              }
            if (match) {
              count++;
              if (first < 0) first = j;
            } else {
              collisions++;
            }
          }
          if (j + m >= n) break;
          ht = ((ht + MOD - (unsigned long long)(unsigned char)text[j] *
                             high % MOD) % MOD * BASE +
               (unsigned long long)(unsigned char)text[j + m]) % MOD;
        }
      }
      printf("%-8s count=%d first=%d\n", pat, count, first);
      {
        int cnt = 0, fpos = -1, t, k;
        for (t = 0; t + m <= n; t++) {
          int match = 1;
          for (k = 0; k < m; k++)
            if (text[t + k] != pat[k]) {
              match = 0;
              break;
            }
          if (match) {
            cnt++;
            if (fpos < 0) fpos = t;
          }
        }
        if (cnt != count || fpos != first) ok = 0;
      }
    }
    printf("collisions=%d\n", collisions);
  }
  printf("verify=%d\n", ok);
  return ok ? 0 : 1;
}
