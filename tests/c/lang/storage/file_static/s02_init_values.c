// FEATURES: lang.decl.storage-static lang.init.scalar lang.init.array lang.init.struct
// File-scope objects with initializers keep them for the whole program run.
#include <stdio.h>
int a = 10;
char c = 'A';
long l = 1234567890123L;
unsigned u = 4000000000u;
short sh = -300;
int arr[3] = {1, 2, 3};
struct P { int x, y; } p = {7, 8};
int main(void) {
  printf("%d %c %ld\n", a, c, l);
  printf("%u\n", u);
  printf("%d\n", sh);
  printf("%d %d %d\n", arr[0], arr[1], arr[2]);
  printf("%d %d\n", p.x, p.y);
  return 0;
}
