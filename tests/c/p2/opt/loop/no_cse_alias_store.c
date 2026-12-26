// p2/opt/loop/no_cse_alias_store: a store through a pointer that may alias the
// loaded location (or a store to an element of the same array) must force a
// reload; two loads of "the same" address can observe different values.
// FEATURES:  lang.opt.ssa lang.expr.addr-deref lang.expr.subscript lang.expr.assign
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long reload_after_store(long *p, long *q) {
  long a = *p;
  *q = 40; /* may alias p */
  long b = *p;
  return a * 1000 + b;
}

static long arr_reload(long *a, int i, int j) {
  long x = a[i];
  a[j] = 5; /* aliases a[i] exactly when i == j */
  return x * 100 + a[i];
}

int main(void) {
  long x = 7, y = 0;
  long r1 = reload_after_store(&x, &x); /* aliased: a=7, b=40 */
  long r2 = reload_after_store(&x, &y); /* distinct: a=40, b=40 */
  long arr[3] = { 1, 2, 3 };
  long r3 = arr_reload(arr, 1, 1); /* same element: 2*100+5 */
  long r4 = arr_reload(arr, 0, 2); /* different elements: 1*100+1 */
  printf("%ld %ld %ld %ld\n", r1, r2, r3, r4);
  return 0;
}
