// FEATURES: lang.init.array lang.stmt.for
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
int arr[10];
int main(void) {
  for (int i = 0; i < 10; i++) arr[i] = i * i;
  int s = 0;
  for (int i = 0; i < 10; i++) s += arr[i];
  printf("%d %d\n", s, arr[7]);
  return 0;
}
