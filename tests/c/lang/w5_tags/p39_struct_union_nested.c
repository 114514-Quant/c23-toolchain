// FEATURES: lang.decl.struct lang.decl.union lang.expr.member
// ORACLE: any
#include <stdio.h>

struct Token {
  int type;
  union {
    long num;
    struct { int len; char text[12]; } str;
  } v;
};

int main(void) {
  struct Token t;
  t.type = 1;
  t.v.num = 123456789L;
  printf("%d %ld\n", t.type, t.v.num);
  t.v.str.len = 5;
  t.v.str.text[0] = 'a'; t.v.str.text[1] = 'b'; t.v.str.text[2] = 'c';
  t.v.str.text[3] = 'd'; t.v.str.text[4] = 'e'; t.v.str.text[5] = 0;
  printf("%d %s\n", t.v.str.len, t.v.str.text);
  return 0;
}
