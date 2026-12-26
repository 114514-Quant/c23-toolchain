// FEATURES: lang.stmt.goto
// MODE: run
#include <stdio.h>
int main(void) {
  int i = 0;
  /* forward jump */
  printf("a");
  goto fwd;
  printf("never");
fwd:
  printf("b");
  /* backward jump forms a loop */
  i++;
  if (i < 3)
    goto fwd2;
  printf("c");
  goto done;
fwd2:
  printf("%d", i);
  goto fwd;
done:
  printf("\n");
  return 0;
}
