// FEATURES: lang.stmt.goto
// MODE: run
#include <stdio.h>
/* the classic goto-cleanup pattern */
static int work(int fail_at) {
  int step1 = 0, step2 = 0;
  step1 = 1;
  if (fail_at == 1)
    goto err1;
  step2 = 2;
  if (fail_at == 2)
    goto err2;
  return 0;
err2:
  step2 = 0;
err1:
  step1 = 0;
  printf("cleanup %d %d\n", step1, step2);
  return -1;
}
int main(void) {
  printf("r=%d\n", work(0));
  printf("r=%d\n", work(1));
  printf("r=%d\n", work(2));
  return 0;
}
