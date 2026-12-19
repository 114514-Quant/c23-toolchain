// FEATURES: lang.stmt.labels-c23
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  int n = 0;
  goto second;
first:
  n += 10;
  goto third;
second:
  n += 1;
  goto first;
third:
  n += 100;
  printf("%d\n", n);
  return 0;
}
