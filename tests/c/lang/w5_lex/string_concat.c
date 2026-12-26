// FEATURES: lang.lex.string-concat
// ORACLE: host
#include <stdio.h>
#include <string.h>
int main(void) {
  printf("%d\n", (int)sizeof("abc" "def"));
  printf("%d\n", (int)strlen("abc" "def"));
  printf("%d\n", ("abc" "def")[3]);
  printf("%d\n", (int)sizeof("a"
           "b"
           "c"));
  printf("%d\n", (int)sizeof("a" "\0" "b"));
  return 0;
}
