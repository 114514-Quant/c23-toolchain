// FEATURES: lang.lex.string-concat lang.init.string-array
// ORACLE: any
#include <stdio.h>
static char s[] = "ab" "cd";
static char t[10] = "x" "y" "z";
static const char *u = "long: " "two";
int main(void) {
  printf("%d %s\n", (int)sizeof s, s);
  printf("%s %d\n", t, t[3]);
  printf("%s\n", u);
  return 0;
}
