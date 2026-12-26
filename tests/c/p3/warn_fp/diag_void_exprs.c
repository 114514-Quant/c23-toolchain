// FEATURES: lang.diag.unused
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wunused-value
// Void-typed expressions always count as having an effect: a cast to void, a
// void call, void arms of ?:, and a comma with void operands.
void v(void);
int f(int c) {
  (void)0;
  c ? (void)0 : (void)0;
  return (c, (void)0, 1);
}
int main(void) { return f(0); }
