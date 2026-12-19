// FEATURES: lang.prog.sort lang.prog.text lang.expr.relational lang.stmt.break-continue
// MODE: run
// EXIT: 0
// ORACLE: any
// Searching a sorted string table: binary search by strcmp, prefix counting via
// lower/upper bounds, and exponential (galloping) search on a sorted int array.
// Every result is cross-checked against a linear scan.
#include <stdio.h>
#include <string.h>

static const char *words[] = {
    "apple",  "anchor", "bishop", "bracket", "candle", "canvas",  "dagger",
    "dawn",   "ember",  "engine", "falcon",  "fern",   "garnet",  "gourd",
    "harbor", "hazel",  "island", "ivory",   "jaguar", "juniper", "kernel",
    "kettle", "latch",  "lotus"};
#define NW ((int)(sizeof words / sizeof words[0]))

/* sort the table in place with insertion sort on strcmp */
static void sort_words(char **w, int n) {
  for (int i = 1; i < n; i++) {
    char *key = w[i];
    int j = i - 1;
    while (j >= 0 && strcmp(w[j], key) > 0) {
      w[j + 1] = w[j];
      j--;
    }
    w[j + 1] = key;
  }
}

static int lin_search(char *const *w, int n, const char *key) {
  for (int i = 0; i < n; i++)
    if (strcmp(w[i], key) == 0)
      return i;
  return -1;
}

static int bin_search(char *const *w, int n, const char *key) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    int c = strcmp(w[mid], key);
    if (c == 0)
      return mid;
    if (c < 0)
      lo = mid + 1;
    else
      hi = mid;
  }
  return -1;
}

/* first index with w[i][0..plen) >= prefix, i.e. lower bound over prefixes */
static int lower_bound_prefix(char *const *w, int n, const char *pre) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (strncmp(w[mid], pre, strlen(pre)) < 0)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo;
}

static int count_prefix_lin(char *const *w, int n, const char *pre) {
  int c = 0;
  size_t plen = strlen(pre);
  for (int i = 0; i < n; i++)
    if (strncmp(w[i], pre, plen) == 0)
      c++;
  return c;
}

static int count_prefix_bin(char *const *w, int n, const char *pre) {
  size_t plen = strlen(pre);
  int lo = lower_bound_prefix(w, n, pre);
  int hi = lo;
  while (hi < n && strncmp(w[hi], pre, plen) == 0)
    hi++;
  return hi - lo;
}

/* first index with v[i] >= t in the sorted array v[0..n), or n */
static int lower_bound_int(const int *v, int n, int t) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] < t)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo;
}

/* exponential (galloping) search for the first v[i] >= t; narrows with binary */
static int gallop_lower_bound(const int *v, int n, int t) {
  if (n == 0 || v[0] >= t)
    return 0;
  int bound = 1;
  while (bound < n && v[bound] < t)
    bound *= 2;
  int lo = bound / 2;
  int hi = (bound < n) ? bound : n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] < t)
      lo = mid + 1;
    else
      hi = mid;
  }
  return lo;
}

int main(void) {
  char *table[NW];
  for (int i = 0; i < NW; i++)
    table[i] = (char *)words[i];
  sort_words(table, NW);
  printf("sorted %d words, first=%s last=%s\n", NW, table[0], table[NW - 1]);

  const char *probes[] = {"ember", "falcon", "kettle", "anchor", "zebra", "apple",
                          "lotus", "gourd", "missing", "jaguar"};
  int nprobes = (int)(sizeof probes / sizeof probes[0]);
  int hits = 0;
  for (int p = 0; p < nprobes; p++) {
    int bi = bin_search(table, NW, probes[p]);
    int li = lin_search(table, NW, probes[p]);
    if (bi != li) {
      printf("MISMATCH %s: bin=%d lin=%d\n", probes[p], bi, li);
      return 1;
    }
    if (bi >= 0)
      hits++;
    printf("probe %-8s -> %d\n", probes[p], bi);
  }
  printf("probe hits: %d of %d\n", hits, nprobes);

  const char *prefixes[] = {"a", "b", "c", "e", "f", "h", "j", "k", "z"};
  int npref = (int)(sizeof prefixes / sizeof prefixes[0]);
  int pref_ok = 1;
  for (int p = 0; p < npref; p++) {
    int cb = count_prefix_bin(table, NW, prefixes[p]);
    int cl = count_prefix_lin(table, NW, prefixes[p]);
    if (cb != cl)
      pref_ok = 0;
    printf("prefix %-3s count=%d\n", prefixes[p], cb);
  }
  printf("prefix counts agree: %d\n", pref_ok);

  static const int nums[] = {-30, -12, -5, 0, 3, 3, 7, 14, 22, 22, 22, 41, 58, 90, 90, 133};
  int nn = (int)(sizeof nums / sizeof nums[0]);
  const int targets[] = {-100, -30, -11, 0, 1, 3, 4, 22, 23, 90, 91, 200};
  int ntargets = (int)(sizeof targets / sizeof targets[0]);
  int gallop_ok = 1;
  for (int q = 0; q < ntargets; q++) {
    int gi = gallop_lower_bound(nums, nn, targets[q]);
    int bi = lower_bound_int(nums, nn, targets[q]);
    if (gi != bi)
      gallop_ok = 0;
    if (gi < nn)
      printf("target %4d -> first index %2d (v=%d)\n", targets[q], gi, nums[gi]);
    else
      printf("target %4d -> first index %2d (past end)\n", targets[q], gi);
  }
  printf("gallop agrees with binary: %d\n", gallop_ok);
  return 0;
}
