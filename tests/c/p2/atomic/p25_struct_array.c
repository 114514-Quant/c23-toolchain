// FEATURES: lang.atomic.qualifier
// MODE: run
// _Atomic members and arrays of atomic objects.
#include <stdio.h>
struct S { _Atomic int n; _Atomic char c; };
int main(void) {
  struct S s = {1, 2};
  s.n += 10;
  s.c += 1;
  _Atomic int arr[3] = {5, 6, 7};
  arr[1] += 10;
  printf("%d %d %d\n", s.n, s.c, arr[1]);
  return 0;
}
