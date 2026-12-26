// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
enum color { RED, GREEN, BLUE };
int classify(char c) {
  switch (c) {
  case 'a':
    return 1;
  case 'z':
    return 2;
  default:
    return 0;
  }
}
int main(void) {
  enum color c = GREEN;
  switch (c) {
  case RED:
    printf("red\n");
    break;
  case GREEN:
    printf("green\n");
    break;
  case BLUE:
    printf("blue\n");
    break;
  }
  printf("a=%d z=%d q=%d\n", classify('a'), classify('z'), classify('q'));
  return 0;
}
