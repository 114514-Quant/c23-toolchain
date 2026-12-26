// FEATURES: lang.atomic.qualifier
#include <stdio.h>
int main(void) {
  _Atomic int i = 0;
  int sum = 0;
  while (i < 5) {
    sum += i;
    i++;
  }
  printf("%d\n", sum);
  for (_Atomic int j = 0; j < 3; j++)
    sum += 10;
  printf("%d\n", sum);
  return 0;
}
