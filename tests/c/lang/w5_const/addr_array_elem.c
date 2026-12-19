// FEATURES: lang.init.static-address
// Address constants: &array[index] forms (C23 6.6p10)
#include <stdio.h>
static int arr[4] = {10, 20, 30, 40};
static int *p1 = &arr[0];
static int *p2 = &arr[2];
static int *p3 = arr + 1;
static int *p4 = &arr[3] - 2;
int main(void) {
  printf("%d %d %d %d\n", *p1, *p2, *p3, *p4);
  printf("%d %d\n", (int)(p2 - arr), (int)(p4 - arr));
  return 0;
}
