// FEATURES: lang.prog.sort lang.expr.arith lang.expr.relational lang.expr.logical
// FEATURES: lang.stmt.while lang.stmt.for lang.stmt.if lang.expr.subscript
// FEATURES: lang.expr.conditional lang.init.array lang.type.int-conv lang.expr.incdec
// EXIT: 0
// ORACLE: any
/* Binary searching: lower/upper bounds and occurrence counts on a sorted
 * array with duplicates, plus a search in a rotated sorted array.
 * Every result is cross-checked against a linear scan. */
#include <stdio.h>

static int sorted[] = {1, 3, 3, 3, 5, 5, 7, 9, 9, 9, 11, 13, 13, 17, 19, 19};
#define SN 16

static int rotated[] = {37, 41, 53, 67, 71, 2, 11, 17, 23, 29};
#define RN 10

static int lower_bound(const int *v, int n, int x) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] < x) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

static int upper_bound(const int *v, int n, int x) {
  int lo = 0, hi = n;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] <= x) lo = mid + 1;
    else hi = mid;
  }
  return lo;
}

static int rotated_find(const int *v, int n, int x) {
  int lo = 0, hi = n - 1;
  while (lo <= hi) {
    int mid = lo + (hi - lo) / 2;
    if (v[mid] == x) return mid;
    if (v[lo] <= v[mid]) {
      if (x >= v[lo] && x < v[mid]) hi = mid - 1;
      else lo = mid + 1;
    } else {
      if (x > v[mid] && x <= v[hi]) lo = mid + 1;
      else hi = mid - 1;
    }
  }
  return -1;
}

int main(void) {
  int queries[] = {0, 1, 2, 3, 5, 8, 9, 13, 19, 20};
  int ok = 1;
  for (int q = 0; q < 10; q++) {
    int x = queries[q];
    int lb = lower_bound(sorted, SN, x);
    int ub = upper_bound(sorted, SN, x);
    int lin_lb = SN, lin_ub = SN;
    for (int i = 0; i < SN; i++) {
      if (lin_lb == SN && sorted[i] >= x) lin_lb = i;
      if (lin_ub == SN && sorted[i] > x) lin_ub = i;
    }
    if (lb != lin_lb || ub != lin_ub) ok = 0;
    printf("x=%2d lb=%2d ub=%2d count=%d\n", x, lb, ub, ub - lb);
  }
  for (int i = 0; i < RN; i++) {
    int idx = rotated_find(rotated, RN, rotated[i]);
    if (idx != i) ok = 0;
    printf("find(%d)=%d ", rotated[i], idx);
  }
  putchar('\n');
  printf("find(42)=%d find(1)=%d\n", rotated_find(rotated, RN, 42), rotated_find(rotated, RN, 1));
  printf("all_ok=%d\n", ok);
  return ok ? 0 : 1;
}
