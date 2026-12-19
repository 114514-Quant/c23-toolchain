// FEATURES: lang.gnu.typeof
// MODE: run
#include <stdio.h>

static int arr[7] = { 1, 2, 3, 4, 5, 6, 7 };
static int fn(int x) { return x + 100; }

int main(void) {
  __typeof__(arr) a2 = { 9, 8, 7, 6, 5, 4, 3 };
  __typeof__(&arr[0]) p = a2;
  printf("%d %d\n", a2[0], a2[6]);
  printf("%d\n", p[2]);
  printf("%zu\n", sizeof(a2) / sizeof(a2[0]));
  __typeof__(fn) *fp = fn;
  printf("%d\n", fp(1));
  __typeof__(&fn) fp2 = fn;
  printf("%d\n", fp2(2));
  __typeof__(arr) *ap = &a2;
  printf("%d\n", (*ap)[1]);
  return 0;
}
