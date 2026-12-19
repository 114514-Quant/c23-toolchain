// FEATURES: pp.func-macro pp.predef-file-line
// MODE: run
// Nested function-like macros: __LINE__ surfaced by an inner macro takes the
// line of the OUTERMOST invocation (each nested expansion inherits the
// location of the token that triggered it).
#include <stdio.h>
#define W() __LINE__
#define N() W()
#define NN() N()
int main(void) {
  int a = NN();
  if (a != 11) { printf("a=%d\n", a); return 1; }
  int b = N();
  if (b != 13) { printf("b=%d\n", b); return 2; }
  /* the outermost call's macro name is on line 17 even though the inner
     ones are written on the same (single) source line */
  int c = NN()
      ;
  if (c != 17) { printf("c=%d\n", c); return 3; }
  puts("func nested ok");
  return 0;
}
