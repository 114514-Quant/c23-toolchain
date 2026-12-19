// FEATURES: lang.prog.sort lang.expr.compound-assign lang.stmt.while lang.type.unsigned-wrap
// MODE: run
// EXIT: 0
// ORACLE: any
// Cost audit: comparison and move counts of insertion sort, top-down merge sort
// and heapsort on identical inputs (random, ascending, descending, few-unique).
// Every output is re-checked for sortedness and permutation.
#include <stdio.h>

typedef struct {
  unsigned long cmp;
  unsigned long moves;
} Cost;

static Cost COST_ZERO;

static int less(int a, int b) { return a < b; }

static void insertion_sort_c(int *v, unsigned n, Cost *c) {
  for (unsigned i = 1; i < n; i++) {
    int x = v[i];
    c->moves++;
    unsigned j = i;
    while (j > 0) {
      c->cmp++;
      if (v[j - 1] <= x)
        break;
      v[j] = v[j - 1];
      c->moves++;
      j--;
    }
    v[j] = x;
    c->moves++;
  }
}

static void merge_c(int *v, unsigned lo, unsigned mid, unsigned hi, int *tmp, Cost *c) {
  unsigned i = lo, j = mid, k = lo;
  while (i < mid && j < hi) {
    c->cmp++;
    tmp[k++] = (v[j] < v[i]) ? v[j++] : v[i++];
    c->moves++;
  }
  while (i < mid) {
    tmp[k++] = v[i++];
    c->moves++;
  }
  while (j < hi) {
    tmp[k++] = v[j++];
    c->moves++;
  }
  for (unsigned t = lo; t < hi; t++) {
    v[t] = tmp[t];
    c->moves++;
  }
}

static void merge_sort_c(int *v, unsigned lo, unsigned hi, int *tmp, Cost *c) {
  if (hi - lo < 2)
    return;
  unsigned mid = lo + (hi - lo) / 2;
  merge_sort_c(v, lo, mid, tmp, c);
  merge_sort_c(v, mid, hi, tmp, c);
  merge_c(v, lo, mid, hi, tmp, c);
}

static void sift_down_c(int *v, unsigned n, unsigned i, Cost *c) {
  for (;;) {
    unsigned l = 2 * i + 1, r = l + 1, big = i;
    if (l < n) {
      c->cmp++;
      if (v[l] > v[big])
        big = l;
    }
    if (r < n) {
      c->cmp++;
      if (v[r] > v[big])
        big = r;
    }
    if (big == i)
      return;
    int t = v[i];
    v[i] = v[big];
    v[big] = t;
    c->moves += 3;
    i = big;
  }
}

static void heap_sort_c(int *v, unsigned n, Cost *c) {
  if (n < 2)
    return;
  for (unsigned i = n / 2; i-- > 0;)
    sift_down_c(v, n, i, c);
  for (unsigned end = n - 1; end > 0; end--) {
    int t = v[0];
    v[0] = v[end];
    v[end] = t;
    c->moves += 3;
    sift_down_c(v, end, 0, c);
  }
}

static int is_sorted(const int *v, unsigned n) {
  for (unsigned i = 0; i + 1 < n; i++)
    if (v[i] > v[i + 1])
      return 0;
  return 1;
}

static int is_perm(const int *a, const int *b, unsigned n) {
  long sa = 0, sb = 0;
  long xa = 0, xb = 0;
  for (unsigned i = 0; i < n; i++) {
    sa += a[i];
    sb += b[i];
    xa ^= a[i];
    xb ^= b[i];
  }
  return sa == sb && xa == xb;
}

static void copy_arr(int *dst, const int *src, unsigned n) {
  for (unsigned i = 0; i < n; i++)
    dst[i] = src[i];
}

#define SZ 40

static void fill_random(int *v, unsigned n, unsigned seed) {
  unsigned s = seed;
  for (unsigned i = 0; i < n; i++) {
    s = s * 1103515245u + 12345u;
    v[i] = (int)(s % 1000u);
  }
}

static void report(const char *name, const int *data, unsigned n, int *tmp) {
  int w[SZ];
  Cost ci = COST_ZERO, cm = COST_ZERO, ch = COST_ZERO;
  copy_arr(w, data, n);
  insertion_sort_c(w, n, &ci);
  printf("  %-9s cmp=%4lu moves=%4lu\n", "insert", ci.cmp, ci.moves);
  if (!is_sorted(w, n) || !is_perm(w, data, n)) {
    printf("  insert BROKEN\n");
    return;
  }
  copy_arr(w, data, n);
  merge_sort_c(w, 0, n, tmp, &cm);
  printf("  %-9s cmp=%4lu moves=%4lu\n", "merge", cm.cmp, cm.moves);
  if (!is_sorted(w, n) || !is_perm(w, data, n)) {
    printf("  merge BROKEN\n");
    return;
  }
  copy_arr(w, data, n);
  heap_sort_c(w, n, &ch);
  printf("  %-9s cmp=%4lu moves=%4lu\n", "heap", ch.cmp, ch.moves);
  if (!is_sorted(w, n) || !is_perm(w, data, n)) {
    printf("  heap BROKEN\n");
    return;
  }
}

int main(void) {
  int rnd[SZ], asc[SZ], desc[SZ], few[SZ], tmp[SZ];
  fill_random(rnd, SZ, 7u);
  for (unsigned i = 0; i < SZ; i++) {
    asc[i] = (int)i;
    desc[i] = (int)(SZ - i);
    few[i] = (int)(i % 4);
  }
  printf("n=%d\n", SZ);
  printf("random:\n");
  report("random", rnd, SZ, tmp);
  printf("ascending:\n");
  report("ascending", asc, SZ, tmp);
  printf("descending:\n");
  report("descending", desc, SZ, tmp);
  printf("few-unique:\n");
  report("few-unique", few, SZ, tmp);
  return 0;
}
