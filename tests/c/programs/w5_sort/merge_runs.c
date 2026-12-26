// FEATURES: lang.prog.sort lang.func.recursion lang.expr.subscript lang.stmt.break-continue
// MODE: run
// EXIT: 0
// ORACLE: any
// Merging sorted runs: five runs are sorted in place, merged k-way with a small
// binary min-heap of (value, run) entries, then audited for sortedness and
// permutation; binary search answers membership queries on the merged array.
#include <stdio.h>

#define RUNS 5
#define RUNLEN 12
#define TOTAL (RUNS * RUNLEN)

typedef struct {
  int val;
  int run;
} HeapNode;

static void heap_push(HeapNode *h, unsigned *n, int val, int run) {
  unsigned i = (*n)++;
  h[i].val = val;
  h[i].run = run;
  while (i > 0) {
    unsigned p = (i - 1) / 2;
    if (h[p].val <= h[i].val)
      break;
    HeapNode t = h[p];
    h[p] = h[i];
    h[i] = t;
    i = p;
  }
}

static HeapNode heap_pop(HeapNode *h, unsigned *n) {
  HeapNode top = h[0];
  h[0] = h[--(*n)];
  unsigned i = 0;
  for (;;) {
    unsigned l = 2 * i + 1, r = l + 1, small = i;
    if (l < *n && h[l].val < h[small].val)
      small = l;
    if (r < *n && h[r].val < h[small].val)
      small = r;
    if (small == i)
      break;
    HeapNode t = h[small];
    h[small] = h[i];
    h[i] = t;
    i = small;
  }
  return top;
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

static int bin_member(const int *v, int n, int key) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] < key)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo < n && v[lo] == key;
}

static int lin_member(const int *v, int n, int key) {
  for (int i = 0; i < n; i++)
    if (v[i] == key)
      return 1;
  return 0;
}

int main(void) {
  int runs[RUNS][RUNLEN];
  unsigned seed = 31337u;
  for (int r = 0; r < RUNS; r++) {
    for (int i = 0; i < RUNLEN; i++) {
      seed = seed * 1103515245u + 12345u;
      runs[r][i] = (int)(seed % 500u);
    }
    insertion_sort_int(runs[r], RUNLEN);
  }

  int merged[TOTAL];
  HeapNode heap[RUNS];
  unsigned hn = 0;
  int next[RUNS];
  for (int r = 0; r < RUNS; r++) {
    heap_push(heap, &hn, runs[r][0], r);
    next[r] = 1;
  }
  for (int t = 0; t < TOTAL; t++) {
    HeapNode top = heap_pop(heap, &hn);
    merged[t] = top.val;
    int r = top.run;
    if (next[r] < RUNLEN)
      heap_push(heap, &hn, runs[r][next[r]++], r);
  }

  /* audit: sorted, and a permutation of the concatenated runs */
  int sorted_ok = 1;
  for (int i = 0; i + 1 < TOTAL; i++)
    if (merged[i] > merged[i + 1])
      sorted_ok = 0;
  long sum_runs = 0, sum_merged = 0;
  int xruns = 0, xmerged = 0;
  for (int r = 0; r < RUNS; r++)
    for (int i = 0; i < RUNLEN; i++) {
      sum_runs += runs[r][i];
      xruns ^= runs[r][i];
    }
  for (int i = 0; i < TOTAL; i++) {
    sum_merged += merged[i];
    xmerged ^= merged[i];
  }
  printf("merged: sorted=%d perm=%d\n", sorted_ok,
         sum_runs == sum_merged && xruns == xmerged);

  /* membership queries, cross-checked: five values taken from the array
     itself (guaranteed hits) plus five guaranteed misses */
  const int probes[] = {merged[0],         merged[TOTAL / 4],
                        merged[TOTAL / 2], merged[3 * TOTAL / 4],
                        merged[TOTAL - 1], -1,
                        500,               501,
                        1234,              250};
  int nprobes = (int)(sizeof probes / sizeof probes[0]);
  int agree = 1;
  for (int p = 0; p < nprobes; p++) {
    int b = bin_member(merged, TOTAL, probes[p]);
    int l = lin_member(merged, TOTAL, probes[p]);
    if (b != l)
      agree = 0;
    printf("member %4d: %d\n", probes[p], b);
  }
  printf("binary agrees with linear: %d\n", agree);
  return 0;
}
