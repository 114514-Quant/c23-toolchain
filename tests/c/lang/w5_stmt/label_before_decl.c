// FEATURES: lang.stmt.labels-c23
// MODE: run
#include <stdio.h>
int main(void) {
  int mode = 1;
  int result = 0;
  if (mode)
    goto compute;
  result = -1;
  goto end;
compute:
  int t = 40; /* C23 6.8.2: a label may precede a declaration */
  result = t + 2;
end:
  printf("result=%d\n", result);
  return 0;
}
