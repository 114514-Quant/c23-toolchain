// FEATURES: lang.stmt.labels-c23 lang.stmt.goto
// MODE: run
// ORACLE: none
#include <stdio.h>
int main(void) {
  int i = 0;
again:
  printf("%d", i);
  i++;
  if (i < 3)
    goto again;
  /* C23: a label may label the closing brace of a block */
  {
    int last = 9;
    printf("%d", last);
  end: }
  printf("\n");
  return 0;
}
