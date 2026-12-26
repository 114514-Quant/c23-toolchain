// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: \.Lcl
// Block-scope struct compound literal.
struct P { int x, y; };
int f(void) {
  struct P p = (struct P){1, 2};
  return p.x + p.y;
}
int main(void) { return f() - 3; }
