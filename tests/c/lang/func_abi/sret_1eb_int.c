// FEATURES: lang.func.struct-ret lang.decl.struct lang.expr.member lang.expr.call
// ORACLE: any
#include <stdio.h>
typedef struct { int x; } S1;
typedef struct { short a; char b; } S2;
typedef struct { char c[3]; } S3;
static S1 mk1(int v) { S1 r = {v}; return r; }
static S2 mk2(short a, char b) { S2 r = {a, b}; return r; }
static S3 mk3(char a, char b, char c) { S3 r = {{a, b, c}}; return r; }
int main(void) {
  S1 a = mk1(42);
  S2 b = mk2(300, 90);
  S3 c = mk3('x', 'y', 'z');
  printf("%d\n", a.x);
  printf("%d %d\n", b.a, b.b);
  printf("%c%c%c\n", c.c[0], c.c[1], c.c[2]);
  printf("%d\n", mk1(7).x);
  return 0;
}
