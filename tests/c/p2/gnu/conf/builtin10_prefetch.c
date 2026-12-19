// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
int main(void) {
  int arr[16];
  for (int i = 0; i < 16; i++)
    arr[i] = i;
  for (int i = 0; i < 16; i++) {
    __builtin_prefetch(&arr[i], 0, 1);
    __builtin_prefetch(arr + i, 1);
  }
  int s = 0;
  for (int i = 0; i < 16; i++)
    s += arr[i];
  printf("%d\n", s);
  return 0;
}
