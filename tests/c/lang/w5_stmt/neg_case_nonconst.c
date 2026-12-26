// FEATURES: lang.diag.constexpr
// MODE: compile-fail
/* C23 6.8.5.3p3: the case label shall be an integer constant expression. */
int f(int n) {
  switch (n) {
  case n: /* n is not an integer constant expression */
    return 1;
  default:
    return 0;
  }
}
int main(void) { return f(1); }
