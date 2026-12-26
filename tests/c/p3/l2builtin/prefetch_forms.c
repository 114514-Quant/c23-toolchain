// FEATURES: lang.gnu.builtins
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int main(void) {
  int arr[16];
  for (int i = 0; i < 16; i++)
    arr[i] = i;
  for (int i = 0; i < 16; i++) {
    __builtin_prefetch(&arr[i], 0, 1);   /* 3 args: read, locality 1 */
    __builtin_prefetch(arr + i, 1);      /* 2 args: write */
    __builtin_prefetch(arr + i);         /* 1 arg */
  }
  /* the address argument is evaluated for its side effects */
  int i = 0;
  __builtin_prefetch(&arr[i++], 0, 1);
  __builtin_prefetch(&arr[i++]);
  printf("%d %d\n", i, arr[3] + arr[4] + arr[15]);
  return 0;
}
