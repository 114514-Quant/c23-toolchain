// FEATURES: lang.prog.sort lang.func.definition lang.expr.arith lang.expr.bitwise lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.if lang.stmt.while lang.expr.subscript lang.expr.compound-assign
// FEATURES: lang.expr.addr-deref lang.type.unsigned-wrap lang.lex.int-hex
// EXIT: 0
// ORACLE: any
/* Heapsort plus extraction of the k largest elements with a min-heap.
 * Sorts a fixed pseudo-random array, verifies sortedness and the permutation
 * checksum, then reports the k largest values via a bounded min-heap. */
#include <stdio.h>

#define N 50
#define K 5

static unsigned long long seed = 0x9E3779B97F4A7C15ULL;

static unsigned int next_u32(void) {
  seed ^= seed >> 12;
  seed ^= seed << 25;
  seed ^= seed >> 27;
  return (unsigned int)((seed * 0x2545F4914F6CDD1DULL) >> 32);
}

static void sift_down_max(int *h, int n, int i) {
  for (;;) {
    int l = 2 * i + 1, r = 2 * i + 2, big = i;
    if (l < n && h[l] > h[big]) big = l;
    if (r < n && h[r] > h[big]) big = r;
    if (big == i) break;
    int t = h[i]; h[i] = h[big]; h[big] = t;
    i = big;
  }
}

static void sift_down_min(int *h, int n, int i) {
  for (;;) {
    int l = 2 * i + 1, r = 2 * i + 2, small = i;
    if (l < n && h[l] < h[small]) small = l;
    if (r < n && h[r] < h[small]) small = r;
    if (small == i) break;
    int t = h[i]; h[i] = h[small]; h[small] = t;
    i = small;
  }
}

int main(void) {
  int a[N];
  unsigned long long sum = 0, xh = 0;
  for (int i = 0; i < N; i++) {
    a[i] = (int)(next_u32() % 500u);
    sum += (unsigned long long)a[i];
    xh ^= (unsigned long long)a[i];
  }
  for (int i = N / 2 - 1; i >= 0; i--) sift_down_max(a, N, i);
  for (int end = N - 1; end > 0; end--) {
    int t = a[0]; a[0] = a[end]; a[end] = t;
    sift_down_max(a, end, 0);
  }
  int sorted = 1;
  unsigned long long sum2 = 0, xh2 = 0;
  for (int i = 0; i < N; i++) {
    if (i > 0 && a[i - 1] > a[i]) sorted = 0;
    sum2 += (unsigned long long)a[i];
    xh2 ^= (unsigned long long)a[i];
  }
  int top[K];
  int nt = 0;
  for (int i = 0; i < N; i++) {
    if (nt < K) {
      top[nt++] = a[i];
      if (nt == K) {
        for (int j = K / 2 - 1; j >= 0; j--) sift_down_min(top, K, j);
      }
    } else if (a[i] > top[0]) {
      top[0] = a[i];
      sift_down_min(top, K, 0);
    }
  }
  for (int i = 0; i < N; i++) printf("%d,", a[i]);
  putchar('\n');
  printf("sorted=%d perm_ok=%d\n", sorted, sum == sum2 && xh == xh2);
  printf("top:");
  for (int i = 0; i < K; i++) printf(" %d", top[i]);
  putchar('\n');
  printf("min=%d max=%d\n", a[0], a[N - 1]);
  return sorted == 1 && sum == sum2 && xh == xh2 ? 0 : 1;
}
