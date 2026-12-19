// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.stmt.switch lang.stmt.switch-fallthrough lang.stmt.goto lang.stmt.break-continue
// Review: CFG simplification (unreachable elimination, block threading, merging)
// must preserve switch dispatch, fallthrough, goto and loop exits.
#include <stdio.h>
static int sw(int x) {
  switch (x) {
    case 0: return 100;
    case 1: return 200;
    case 2: return 100;      /* duplicate target with case 0 */
    default: return -x;
  }
}
static int fall(int x) {
  int r = 0;
  switch (x) {
    case 0: r += 1;
    case 1: r += 2; break;
    case 2: r += 4;
    default: r += 8;
  }
  return r;
}
static int empty_cases(int x) {
  switch (x) {
    case 0:
    case 1:
    case 2: return 7;
    case 3: break;
    default: return 9;
  }
  return 8;
}
static int loop_mixed(int n) {
  int s = 0, i = 0;
  while (i < n) {
    i++;
    if (i == 3) continue;
    if (i > 8) break;
    s += i;
  }
  return s;
}
static int gotofn(int *a, int n, int t) {
  int found = -2;
  for (int i = 0; i < n; i++) { if (a[i] == t) { found = i; goto done; } }
  found = -1;
done:
  return found;
}
int main(void) {
  printf("%d %d %d %d\n", sw(0), sw(1), sw(2), sw(9));
  printf("%d %d %d\n", fall(0), fall(1), fall(2));
  printf("%d %d %d\n", empty_cases(1), empty_cases(3), empty_cases(5));
  printf("%d %d\n", loop_mixed(10), loop_mixed(2));
  int a[4] = {3, 1, 4, 1};
  printf("%d %d\n", gotofn(a, 4, 4), gotofn(a, 4, 9));
  return 0;
}
