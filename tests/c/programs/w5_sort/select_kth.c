// FEATURES: lang.prog.sort lang.func.recursion lang.expr.arith lang.stmt.while
// MODE: run
// EXIT: 0
// ORACLE: any
// Order statistics: quickselect with median-of-3 pivots and a median-of-medians
// select (groups of 5). Every rank 0..N-1 is checked against a sorted reference
// copy, on data with many duplicates.
#include <stdio.h>

static unsigned lcg_state = 20261215u;
static unsigned lcg(void) {
  lcg_state = lcg_state * 1664525u + 1013904223u;
  return lcg_state >> 8;
}

static void swap_int(int *a, int *b) {
  int t = *a;
  *a = *b;
  *b = t;
}

static void insertion_sort_int(int *v, unsigned n) {
  for (unsigned i = 1; i < n; i++) {
    int x = v[i];
    unsigned j = i;
    while (j > 0 && v[j - 1] > x) {
      v[j] = v[j - 1];
      j--;
    }
    v[j] = x;
  }
}

static int median3(int a, int b, int c) {
  if ((a <= b && b <= c) || (c <= b && b <= a))
    return b;
  if ((b <= a && a <= c) || (c <= a && a <= b))
    return a;
  return c;
}

/* 3-way (Dutch national flag) partition of v[lo..hi) around p; *lt/*gt bound
   the == p block afterwards. Permutes v. */
static void partition3(int *v, unsigned lo, unsigned hi, int p, unsigned *lt, unsigned *gt) {
  unsigned i = lo, l = lo, g = hi;
  while (i < g) {
    if (v[i] < p)
      swap_int(&v[i++], &v[l++]);
    else if (v[i] > p)
      swap_int(&v[i], &v[--g]);
    else
      i++;
  }
  *lt = l;
  *gt = g;
}

/* value of rank k (0-based) in v[lo..hi); permutes v[lo..hi) */
static int quickselect(int *v, unsigned lo, unsigned hi, unsigned k) {
  for (;;) {
    unsigned n = hi - lo;
    if (n <= 12) {
      insertion_sort_int(v + lo, n);
      return v[lo + k];
    }
    int p = median3(v[lo], v[lo + n / 2], v[hi - 1]);
    unsigned lt, gt;
    partition3(v, lo, hi, p, &lt, &gt);
    if (k < lt - lo)
      hi = lt;
    else if (k < gt - lo)
      return p;
    else {
      k -= gt - lo;
      lo = gt;
    }
  }
}

/* worst-case linear selection: median-of-medians, groups of 5 */
static int mom_select(int *v, unsigned n, unsigned k, int *scratch) {
  if (n <= 12) {
    insertion_sort_int(v, n);
    return v[k];
  }
  unsigned groups = n / 5;
  for (unsigned g = 0; g < groups; g++) {
    unsigned base = g * 5;
    unsigned size = (n - base < 5) ? n - base : 5;
    insertion_sort_int(v + base, size);
    scratch[g] = v[base + size / 2];
  }
  int pivot = mom_select(scratch, groups, groups / 2, scratch + groups);
  unsigned lt, gt;
  partition3(v, 0, n, pivot, &lt, &gt);
  if (k < lt)
    return mom_select(v, lt, k, scratch);
  if (k < gt)
    return pivot;
  return mom_select(v + gt, n - gt, k - gt, scratch);
}

#define N 64
#define MAXV 20 /* values are in [-MAXV, MAXV) */

int main(void) {
  int data[N], ref[N], qs[N], mo[N], scratch[N];
  unsigned hist[2 * MAXV];
  for (unsigned i = 0; i < 2 * MAXV; i++)
    hist[i] = 0;
  for (unsigned i = 0; i < N; i++) {
    data[i] = (int)(lcg() % (2 * MAXV)) - MAXV;
    hist[data[i] + MAXV]++;
  }
  for (unsigned i = 0; i < N; i++) {
    ref[i] = data[i];
    qs[i] = data[i];
    mo[i] = data[i];
  }
  insertion_sort_int(ref, N);

  unsigned bad_qs = 0, bad_mom = 0;
  for (unsigned k = 0; k < N; k++) {
    if (quickselect(qs, 0, N, k) != ref[k])
      bad_qs++;
    if (mom_select(mo, N, k, scratch) != ref[k])
      bad_mom++;
  }
  printf("ranks checked: %u\n", (unsigned)N);
  printf("mismatches: quickselect=%u mom=%u\n", bad_qs, bad_mom);

  /* ranks occupied by the value 0 */
  unsigned lo0 = 0;
  for (unsigned i = 0; i < MAXV; i++)
    lo0 += hist[i]; /* all values < 0 */
  unsigned cnt0 = hist[MAXV];
  printf("value 0 occupies ranks [%u, %u), count=%u\n", lo0, lo0 + cnt0, cnt0);
  int got_lo = quickselect(qs, 0, N, lo0);
  int got_hi = quickselect(qs, 0, N, lo0 + cnt0 - 1);
  printf("quickselect at first/last rank of 0: %d %d\n", got_lo, got_hi);

  unsigned long long sum_ref = 0, sum_qs = 0, sum_mo = 0;
  for (unsigned i = 0; i < N; i++) {
    sum_ref += (unsigned long long)ref[i];
    sum_qs += (unsigned long long)qs[i];
    sum_mo += (unsigned long long)mo[i];
  }
  printf("perm sums equal: %d %d\n", sum_ref == sum_qs, sum_ref == sum_mo);
  printf("sample ranks 0, N/2, N-1: %d %d %d\n", ref[0], ref[N / 2], ref[N - 1]);
  return 0;
}
