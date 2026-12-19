// r08: statement expressions — evaluation.  The last expression statement is the value of
// the whole construct and is evaluated exactly once (it is not also emitted as a body
// statement); each occurrence of a statement expression in a larger expression is evaluated
// on its own; && and || short-circuit them; aggregates decay like ordinary expressions.
// FEATURES: lang.gnu.stmt-expr lang.expr.assign
#include <stdio.h>
struct Big { long a, b, c, d; };
struct Big mk(int x) { struct Big r = {x, x + 1, x + 2, x + 3}; return r; }
int main(void) {
  int c = 0;
  int r = ({ c++; c; });
  printf("%d %d\n", r, c);                    /* 1 1 */
  c = 0;
  int s = ({ c++; 10; }) + ({ c++; 20; });
  printf("%d %d\n", s, c);                    /* 30 2 */
  c = 0;
  int t = ({ c++; 0; }) && ({ c++; 1; });
  printf("%d %d\n", t, c);                    /* 0 1 */
  int a[3] = {10, 20, 30};
  printf("%d %zu\n", a[({ 1; })], sizeof(({ 1; })));  /* 20 4 */
  int *p = ({ int b[2] = {1, 2}; b; });
  printf("%d %d\n", p[0], p[1]);              /* 1 2 */
  struct Big b = ({ struct Big q = mk(10); q; });
  printf("%ld %ld %ld %ld\n", b.a, b.b, b.c, b.d);  /* 10 11 12 13 */
  return 0;
}
