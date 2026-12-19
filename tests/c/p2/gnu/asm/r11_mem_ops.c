// MODE: run
// FEATURES: lang.gnu.asm-constraints
#include <stdio.h>
int main(void) {
  /* =m outputs through a pointer, struct members and an array element */
  int a = 0;
  int *p = &a;
  __asm__ ("movl $10, %0" : "=m"(*p));
  struct S { int x, y; } s = { 0, 0 };
  __asm__ ("movl $20, %0\n\tmovl $21, %1" : "=m"(s.x), "=m"(s.y));
  int arr[4] = { 0, 0, 0, 0 };
  __asm__ ("movl $5, %0" : "=m"(arr[2]));
  printf("%d %d %d %d\n", a, s.x, s.y, arr[2]);
  return 0;
}
