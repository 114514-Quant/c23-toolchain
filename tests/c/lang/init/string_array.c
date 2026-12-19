// FEATURES: lang.init.string-array lang.lex.string-lit
// ORACLE: any
#include <stdio.h>
#include <string.h>
int main(void) {
  char s1[6] = "hello";
  char s2[5] = "abcd";
  char s3[3] = "abc";
  char s4[] = "xy";
  char s5[8] = "a\0b";
  printf("%zu %s\n", strlen(s1), s1);
  printf("%zu %s\n", strlen(s2), s2);
  printf("%d %d %d\n", s3[0], s3[1], s3[2]);
  printf("%zu %d\n", sizeof s4, s4[1]);
  for (int i = 0; i < 5; i++) printf("%d ", s5[i]);
  printf("\n");
  return 0;
}
