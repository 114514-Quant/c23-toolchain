// FEATURES: lang.stmt.switch
// MODE: run
#include <stdio.h>
#include <limits.h>
int main(void) {
  /* negative case labels */
  int v = -3;
  switch (v) {
  case -1: printf("m1\n"); break;
  case -3: printf("m3\n"); break;
  case INT_MIN: printf("min\n"); break;
  default: printf("other\n");
  }
  /* large case labels on long */
  long big = 5000000000L;
  switch (big) {
  case 4000000000L: printf("4G\n"); break;
  case 5000000000L: printf("5G\n"); break;
  default: printf("big-other\n");
  }
  /* switch on unsigned, wrap-around comparison is exact */
  unsigned u = 4294967295u;
  switch (u) {
  case 0u: printf("u0\n"); break;
  case 4294967295u: printf("umax\n"); break;
  default: printf("uother\n");
  }
  /* switch on char */
  char c = 'q';
  switch (c) {
  case 'a': printf("a\n"); break;
  case 'q': printf("q\n"); break;
  default: printf("cother\n");
  }
  return 0;
}
