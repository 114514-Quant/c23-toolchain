// FEATURES: lang.stmt.null lang.stmt.while
// MODE: run
#include <stdio.h>
int main(void) {
  /* null statement as loop body */
  int i = 0;
  while (i++ < 5)
    ;
  printf("i=%d\n", i);
  /* null statement in an if branch */
  if (1)
    ;
  else
    printf("never\n");
  /* stray semicolons */
  ;
  ;;
  printf("ok\n");
  /* for with null body */
  int n = 0;
  for (int k = 0; k < 4; k++)
    n++;
  printf("n=%d\n", n);
  return 0;
}
