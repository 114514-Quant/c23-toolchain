// FEATURES: lang.gnu.alt-keywords
// MODE: run
#include <stdio.h>

static __inline__ int inc(int x) { return x + 1; }
static int add2(int *__restrict__ a, int *__restrict__ b) { return *a + *b; }

int main(void) {
  __const__ int c = 5;
  __signed__ int s = -3;
  __volatile__ int v = 0;
  v = 1;
  int arr[2] = { 4, 5 };
  printf("%d\n", inc(41));
  printf("%d\n", add2(&arr[0], &arr[1]));
  printf("%d %d %d\n", c, s, v);
  __typeof__(c) c2 = c;
  printf("%d\n", c2);
  return 0;
}
