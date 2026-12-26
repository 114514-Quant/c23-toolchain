// FEATURES: lang.prog.sort lang.func.definition lang.expr.arith lang.expr.logical lang.expr.relational
// FEATURES: lang.stmt.for lang.stmt.if lang.decl.struct lang.decl.typedef lang.expr.member
// FEATURES: lang.init.struct lang.expr.subscript lang.expr.compound-assign lang.stmt.compound-scope
// EXIT: 0
// ORACLE: any
/* Bottom-up (non-recursive) merge sort on (key, seq) records.
 * Verifies the result is sorted and STABLE: records with equal keys keep
 * their original input order (checked via the seq field). */
#include <stdio.h>

#define N 24

typedef struct {
  int key;
  int seq;
} Rec;

static Rec in[N] = {
    {37, 0}, {5, 1}, {37, 2}, {82, 3}, {19, 4}, {5, 5},  {37, 6}, {64, 7},
    {1, 8},  {82, 9}, {50, 10}, {19, 11}, {5, 12}, {73, 13}, {37, 14}, {64, 15},
    {90, 16}, {1, 17}, {50, 18}, {28, 19}, {73, 20}, {5, 21}, {28, 22}, {90, 23}};

static Rec tmp[N];

static void merge(Rec *dst, int lo, int mid, int hi) {
  int i = lo, j = mid, k = lo;
  while (i < mid && j < hi) {
    if (dst[i].key <= dst[j].key) tmp[k++] = dst[i++];
    else tmp[k++] = dst[j++];
  }
  while (i < mid) tmp[k++] = dst[i++];
  while (j < hi) tmp[k++] = dst[j++];
  for (int t = lo; t < hi; t++) dst[t] = tmp[t];
}

int main(void) {
  Rec v[N];
  for (int i = 0; i < N; i++) v[i] = in[i];
  for (int width = 1; width < N; width *= 2)
    for (int lo = 0; lo < N; lo += 2 * width) {
      int mid = lo + width < N ? lo + width : N;
      int hi = lo + 2 * width < N ? lo + 2 * width : N;
      merge(v, lo, mid, hi);
    }

  int sorted = 1, stable = 1;
  for (int i = 0; i < N; i++) {
    if (i > 0 && v[i - 1].key > v[i].key) sorted = 0;
    if (i > 0 && v[i - 1].key == v[i].key && v[i - 1].seq > v[i].seq) stable = 0;
  }
  long long keysum = 0, seqsum = 0;
  for (int i = 0; i < N; i++) {
    keysum += v[i].key;
    seqsum += v[i].seq;
  }
  for (int i = 0; i < N; i++) printf("%d:%d ", v[i].key, v[i].seq);
  putchar('\n');
  printf("sorted=%d stable=%d keysum=%lld seqsum=%lld\n", sorted, stable, keysum, seqsum);
  return sorted == 1 && stable == 1 && seqsum == N * (N - 1) / 2 ? 0 : 1;
}
