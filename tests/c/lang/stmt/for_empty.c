// FEATURES: lang.stmt.for
// MODE: run
#include <stdio.h>
int main(void) {
  /* empty init and increment, expression clauses */
  int i = 0;
  for (; i < 3;)
    i++;
  printf("i=%d\n", i);

  /* comma operator in clauses */
  int a, b;
  for (a = 0, b = 5; a < b; a++, b--)
    ;
  printf("a=%d b=%d\n", a, b);

  /* loop variable declared outside, modified inside */
  int k = 10;
  for (; k > 0; k -= 3)
    ;
  printf("k=%d\n", k);

  /* for with a null statement body */
  int c = 0;
  for (c = 0; c < 4; c++)
    ;
  printf("c=%d\n", c);
  return 0;
}
