// FEATURES: lang.type.char-signed
// MODE: run
#include <limits.h>
#include <stdio.h>
int main(void) {
  char c1 = 200;  /* wraps to -56 */
  char c2 = 0x80; /* -128 */
  char c3 = -1;
  printf("%d %d %d\n", (int)c1, (int)c2, (int)c3);
  printf("%d %d\n", CHAR_MIN, CHAR_MAX);
  printf("%d\n", (char)(100 + 100)); /* 200 -> -56 */
  if (c3 < 0)
    printf("neg\n");
  else
    printf("pos\n");
  return 0;
}
