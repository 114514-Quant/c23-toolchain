// r07: statement expressions — control flow.  goto/break/continue/return inside a statement
// expression keep referring to the enclosing loop / switch / function; a label at the end of
// a statement expression binds to the value of the last expression statement.
// FEATURES: lang.gnu.stmt-expr lang.stmt.goto
#include <stdio.h>
static int g(void) { int q = ({ return 44; 1; }); return q; }

int main(void) {
  /* goto out of a statement expression */
  int v = ({ int t = 1; if (t) goto out; 0; });
  printf("no %d\n", v);
  return 1;
out:
  printf("out\n");
  /* break and continue inside a statement expression inside a loop */
  int sum = 0;
  for (int i = 0; i < 10; i++) {
    int x = ({ if (i == 3) continue; if (i == 8) break; i; });
    sum += x;
  }
  printf("%d\n", sum);            /* 0+1+2+4+5+6+7 = 25 */
  /* break out of a switch from inside a statement expression */
  int r = 0;
  switch (1) { case 1: ({ break; }); r = 5; }
  printf("%d\n", r);              /* 0: break leaves the switch */
  /* return from inside a statement expression */
  printf("%d\n", g());            /* 44 */
  /* label at the end of a statement expression */
  int w = ({ goto l; 1; l: 5; });
  printf("%d\n", w);              /* 5 */
  /* goto out of a nested statement expression */
  int n = ({ int t = ({ goto done; 0; }); t; });
  printf("no %d\n", n);
  return 1;
done:
  printf("done\n");
  return 0;
}
