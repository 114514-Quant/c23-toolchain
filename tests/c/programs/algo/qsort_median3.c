// FEATURES: lang.prog.sort lang.func.definition lang.func.recursion lang.expr.arith lang.expr.bitwise
// FEATURES: lang.expr.logical lang.expr.relational lang.stmt.for lang.stmt.if lang.stmt.while
// FEATURES: lang.stmt.break-continue lang.type.unsigned-wrap lang.lex.int-hex lang.init.array
// FEATURES: lang.expr.subscript lang.expr.compound-assign lang.expr.addr-deref
// EXIT: 0
// ORACLE: any
/* Quicksort with median-of-3 pivot and insertion sort for short ranges.
 * Sorts a fixed pseudo-random array (xorshift32), then verifies the result:
 * non-decreasing order, same element sum and xor as the input. */
#include <stdio.h>

#define N 64

static unsigned int rng_state = 0x12345678u;

static unsigned int xorshift32(void) {
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  rng_state ^= rng_state << 5;
  return rng_state;
}

static void swap_int(int *a, int *b) { int t = *a; *a = *b; *b = t; }

static void insertion_sort(int *v, int n) {
  for (int i = 1; i < n; i++) {
    int key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) {
      v[j + 1] = v[j];
      j--;
    }
    v[j + 1] = key;
  }
}

static int median3(int a, int b, int c) {
  if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

static void quicksort(int *v, int lo, int hi) {
  while (lo < hi) {
    if (hi - lo < 12) {
      insertion_sort(v + lo, hi - lo + 1);
      break;
    }
    int pivot = median3(v[lo], v[lo + (hi - lo) / 2], v[hi]);
    int i = lo, j = hi;
    while (i <= j) {
      while (v[i] < pivot) i++;
      while (v[j] > pivot) j--;
      if (i <= j) {
        swap_int(&v[i], &v[j]);
        i++;
        j--;
      }
    }
    if (j - lo < hi - i) {
      quicksort(v, lo, j);
      lo = i;
    } else {
      quicksort(v, i, hi);
      hi = j;
    }
  }
}

int main(void) {
  int a[N];
  unsigned long long sum = 0, xh = 0;
  for (int i = 0; i < N; i++) {
    a[i] = (int)(xorshift32() % 1000u);
    sum += (unsigned long long)a[i];
    xh ^= (unsigned long long)a[i];
  }

  quicksort(a, 0, N - 1);

  int sorted = 1;
  unsigned long long sum2 = 0, xh2 = 0;
  for (int i = 0; i < N; i++) {
    if (i > 0 && a[i - 1] > a[i]) sorted = 0;
    sum2 += (unsigned long long)a[i];
    xh2 ^= (unsigned long long)a[i];
  }
  for (int i = 0; i < N; i++) {
    printf("%4d", a[i]);
    if (i % 8 == 7 || i == N - 1) putchar('\n');
  }
  printf("sorted=%d sum=%llu xor=%llu\n", sorted, sum, xh);
  printf("sum_ok=%d xor_ok=%d min=%d max=%d\n", sum == sum2, xh == xh2, a[0], a[N - 1]);
  return sorted == 1 && sum == sum2 && xh == xh2 ? 0 : 1;
}
