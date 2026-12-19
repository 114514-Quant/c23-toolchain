// FEATURES: lang.expr.cast
// ORACLE: any
#include <stdio.h>
int counter;
void bump(void) { counter++; }
int get(void) { return counter; }
int main(void) {
  (void)0;                 /* cast a constant to void */
  (void)get();             /* discard a value */
  (void)bump();            /* cast a void call to void */
  printf("%d\n", counter); /* 1 */
  /* nested casts */
  printf("%d\n", (int)(unsigned char)-1 + 1); /* 255 + 1 */
  printf("%d\n", (unsigned char)-1 + 1);      /* promoted, 255 + 1 */
  printf("%d\n", (int)-1.9);
  /* cast of a parenthesized assignment expression */
  int a = 5;
  printf("%d\n", (int)(a += 3));
  printf("%d\n", a);
  return 0;
}
