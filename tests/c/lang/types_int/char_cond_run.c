// FEATURES: lang.type.char-signed
// MODE: run
#include <stdio.h>
int main(void) {
  char c = -1;
  if (c < 0)
    printf("neg\n");
  else
    printf("pos\n");
  unsigned char u = 200;
  if (u > 100)
    printf("big\n");
  printf("%d\n", c == -1);
  printf("%d\n", u == 200);
  return 0;
}
