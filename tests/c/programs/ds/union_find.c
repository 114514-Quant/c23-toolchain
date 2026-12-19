// FEATURES: lang.prog.data-structures lang.decl.array-declarator lang.stmt.for
// MODE: run
// EXIT: 0
// ORACLE: any
// Union-find (disjoint set) with union by size and path compression.
#include <stdio.h>

#define N 10

static int parent[N];
static unsigned size_[N];

static void init(void) {
  for (int i = 0; i < N; i++) {
    parent[i] = i;
    size_[i] = 1;
  }
}

static int find(int x) {
  while (parent[x] != x) {
    parent[x] = parent[parent[x]]; /* path halving */
    x = parent[x];
  }
  return x;
}

static void unite(int a, int b) {
  int ra = find(a), rb = find(b);
  if (ra == rb)
    return;
  if (size_[ra] < size_[rb]) {
    int t = ra;
    ra = rb;
    rb = t;
  }
  parent[rb] = ra;
  size_[ra] += size_[rb];
}

static int same_set(int a, int b) { return find(a) == find(b); }

int main(void) {
  init();
  unite(1, 2);
  unite(3, 4);
  unite(2, 3);
  unite(5, 6);
  unite(7, 8);
  unite(6, 7);
  unite(0, 9);

  printf("1~4:%d 1~5:%d 0~9:%d 0~7:%d\n", same_set(1, 4), same_set(1, 5), same_set(0, 9),
         same_set(0, 7));

  /* count distinct sets and their sizes */
  unsigned roots[N] = {0};
  int nsets = 0;
  for (int i = 0; i < N; i++) {
    int r = find(i);
    if (!roots[r]) {
      roots[r] = 1;
      nsets++;
    }
  }
  printf("sets=%d\n", nsets);

  unite(4, 5);
  unite(9, 8);
  nsets = 0;
  for (int i = 0; i < N; i++)
    roots[i] = 0;
  for (int i = 0; i < N; i++) {
    int r = find(i);
    if (!roots[r]) {
      roots[r] = 1;
      nsets++;
    }
  }
  printf("sets=%d size(0)=%u size(1)=%u\n", nsets, size_[find(0)], size_[find(1)]);
  printf("all together: %d\n", same_set(0, 1));
  return 0;
}
