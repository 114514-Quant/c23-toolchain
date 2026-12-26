// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  int mem = 100;
  __asm__ ("addl $1, %0" : "+m"(mem));
  int src = 7, dst = 0;
  __asm__ ("movl %1, %0" : "=r"(dst) : "m"(src));
  int arr[3] = { 5, 6, 7 };
  int sum = 0;
  __asm__ ("movl %1, %0\n\taddl %2, %0\n\taddl %3, %0"
           : "=&r"(sum) : "m"(arr[0]), "m"(arr[1]), "m"(arr[2]));
  printf("%d %d %d\n", mem, dst, sum);
  return 0;
}
