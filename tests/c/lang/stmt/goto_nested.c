// FEATURES: lang.stmt.goto lang.stmt.break-continue
// MODE: run
#include <stdio.h>
int main(void) {
  /* goto out of nested loops */
  int found_i = -1, found_j = -1, steps = 0;
  for (int i = 0; i < 10; i++) {
    for (int j = 0; j < 10; j++) {
      steps++;
      if (i * j == 12) {
        found_i = i;
        found_j = j;
        goto out;
      }
    }
  }
out:
  printf("found %d*%d steps=%d\n", found_i, found_j, steps);

  /* goto skipping over an initializer is fine when the variable is not used */
  int x = 0;
  goto skip;
  x = 5;
skip:
  printf("x=%d\n", x);
  return 0;
}
