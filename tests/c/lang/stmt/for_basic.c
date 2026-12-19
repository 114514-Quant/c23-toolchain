// FEATURES: lang.stmt.for lang.stmt.for-decl
// MODE: run
#include <stdio.h>
int main(void) {
  int sum = 0;
  for (int i = 0; i < 5; i++)
    sum += i;
  printf("sum=%d\n", sum);

  /* declaration in the loop: i is out of scope afterwards */
  int i = 100;
  for (int i = 0; i < 3; i++)
    ;
  printf("outer i=%d\n", i);

  /* multiple init and increment expressions */
  for (int a = 0, b = 10; a < b; a += 2, b -= 3)
    printf("a=%d b=%d ", a, b);
  printf("\n");

  /* empty clauses: for(;;) with break */
  int n = 0;
  for (;;) {
    n++;
    if (n == 4)
      break;
  }
  printf("n=%d\n", n);
  return 0;
}
