// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
enum color { RED, GREEN = 5, BLUE };
static int f(enum color c) {
  int r = 0;
  switch (c) {
  case RED: r = 1; break;
  case GREEN: r = 2; break;
  case BLUE: r = 3; break;
  }
  return r;
}
int main(void) {
  printf("%d %d %d %d\n", f(RED), f(GREEN), f(BLUE), f((enum color)99));
  return 0;
}
