// FEATURES: lang.stmt.labels-c23
// MODE: run
// ORACLE: none
#include <stdio.h>
int main(void) {
  int visits = 0;
  int i = 0;
loop:
  visits++;
  i++;
  if (i < 3)
    goto loop;
  printf("visits=%d\n", visits);
  if (visits != 3)
    return 1;
  goto done;
done: } /* C23 6.8.2: a label may appear at the end of a block */
