// v04: elements of a volatile array: each read and write of arr[2] is its own
// access; the optimizer must not keep the first load's value for the second.
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile int arr[4];
int main(void) {
  for (int i = 0; i < 4; i++) arr[i] = i * i;
  int a = arr[2];
  int b = arr[2];
  arr[1] = a + b;
  printf("%d %d %d\n", a, b, arr[1]);
  return 0;
}
