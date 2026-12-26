// FEATURES: lang.prog.sort lang.decl.struct lang.expr.subscript lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
// Stability audit: insertion sort and merge sort are stable (equal keys keep the
// original relative order); the selection sort and the Hoare-partition quicksort
// below reorder equal keys, which the audit reports.
#include <stdio.h>

typedef struct {
  int key;
  int id;
} Pair;

static void insertion_sort(Pair *v, unsigned n) {
  for (unsigned i = 1; i < n; i++) {
    Pair x = v[i];
    unsigned j = i;
    while (j > 0 && v[j - 1].key > x.key) {
      v[j] = v[j - 1];
      j--;
    }
    v[j] = x;
  }
}

static void merge_sort(Pair *v, Pair *tmp, unsigned lo, unsigned hi) {
  if (hi - lo < 2)
    return;
  unsigned mid = lo + (hi - lo) / 2;
  merge_sort(v, tmp, lo, mid);
  merge_sort(v, tmp, mid, hi);
  unsigned i = lo, j = mid, k = lo;
  while (i < mid && j < hi)
    tmp[k++] = (v[j].key < v[i].key) ? v[j++] : v[i++]; /* tie keeps left: stable */
  while (i < mid)
    tmp[k++] = v[i++];
  while (j < hi)
    tmp[k++] = v[j++];
  for (unsigned t = lo; t < hi; t++)
    v[t] = tmp[t];
}

static void selection_sort(Pair *v, unsigned n) {
  for (unsigned i = 0; i + 1 < n; i++) {
    unsigned m = i;
    for (unsigned j = i + 1; j < n; j++)
      if (v[j].key < v[m].key)
        m = j;
    if (m != i) {
      Pair t = v[i];
      v[i] = v[m];
      v[m] = t;
    }
  }
}

static void quick_sort(Pair *v, int lo, int hi) {
  if (lo >= hi)
    return;
  int p = v[lo + (unsigned)(hi - lo) / 2].key;
  int i = lo, j = hi;
  while (i <= j) {
    while (v[i].key < p)
      i++;
    while (v[j].key > p)
      j--;
    if (i <= j) {
      Pair t = v[i];
      v[i] = v[j];
      v[j] = t;
      i++;
      j--;
    }
  }
  quick_sort(v, lo, j);
  quick_sort(v, i, hi);
}

static int is_sorted(const Pair *v, unsigned n) {
  for (unsigned i = 0; i + 1 < n; i++)
    if (v[i].key > v[i + 1].key)
      return 0;
  return 1;
}

static int is_perm(const Pair *v, unsigned n, long sum, long x) {
  long s = 0, xx = 0;
  for (unsigned i = 0; i < n; i++) {
    s += v[i].id;
    xx ^= v[i].id;
  }
  return s == sum && xx == x;
}

static int is_stable(const Pair *v, unsigned n) {
  for (unsigned i = 0; i + 1 < n; i++)
    if (v[i].key == v[i + 1].key && v[i].id > v[i + 1].id)
      return 0;
  return 1;
}

#define N 24

int main(void) {
  static const int keys[N] = {1002, 1000, 1004, 1002, 1001, 1000, 1003, 1002,
                              1000, 1004, 1001, 1002, 1003, 1000, 1004, 1001,
                              1002, 1003, 1001, 1004, 1002, 1000, 1003, 1001};
  Pair base[N], ins[N], mg[N], sel[N], qk[N], tmp[N];
  long sum = 0, x = 0;
  for (unsigned i = 0; i < N; i++) {
    base[i].key = keys[i];
    base[i].id = (int)i;
    sum += (long)i;
    x ^= (long)i;
  }
  for (unsigned i = 0; i < N; i++) {
    ins[i] = base[i];
    mg[i] = base[i];
    sel[i] = base[i];
    qk[i] = base[i];
  }
  insertion_sort(ins, N);
  merge_sort(mg, tmp, 0, N);
  selection_sort(sel, N);
  quick_sort(qk, 0, (int)N - 1);

  const char *names[4] = {"insertion", "merge", "selection", "quick"};
  const Pair *all[4] = {ins, mg, sel, qk};
  int stable_flags[4];
  for (int a = 0; a < 4; a++) {
    stable_flags[a] = is_stable(all[a], N);
    printf("%-9s sorted=%d perm=%d stable=%d\n", names[a], is_sorted(all[a], N),
           is_perm(all[a], N, sum, x), stable_flags[a]);
  }
  printf("stable pair agrees: %d\n", stable_flags[0] == 1 && stable_flags[1] == 1);
  printf("unstable pair differs: %d\n", stable_flags[2] == 0 || stable_flags[3] == 0);

  int probe = 1002;
  printf("key=%d ids insertion:", probe);
  for (unsigned i = 0; i < N; i++)
    if (ins[i].key == probe)
      printf(" %d", ins[i].id);
  printf("\n");
  printf("key=%d ids selection:", probe);
  for (unsigned i = 0; i < N; i++)
    if (sel[i].key == probe)
      printf(" %d", sel[i].id);
  printf("\n");
  printf("key=%d ids quick:    ", probe);
  for (unsigned i = 0; i < N; i++)
    if (qk[i].key == probe)
      printf(" %d", qk[i].id);
  printf("\n");
  return 0;
}
