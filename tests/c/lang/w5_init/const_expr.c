// FEATURES: lang.init.scalar lang.init.static-address
// ORACLE: any
#include <stdio.h>
enum E { E1 = 3, E2 = E1 * 4 };
static int t1 = 3 * 4 - 2;
static int t2 = E2;
static int t3 = 1 ? 2 : 3;
static int t4 = sizeof(int) * 10;
static int arr[6];
static int *t5 = &arr[3];
int main(void) {
  printf("%d %d %d %d %d\n", t1, t2, t3, t4, t5 - arr);
  return 0;
}
