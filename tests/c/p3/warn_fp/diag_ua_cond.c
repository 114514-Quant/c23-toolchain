// FEATURES: lang.diag.uninitialized
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wmaybe-uninitialized
// A variable assigned in one conjunct of a && condition is definite on the
// path where the condition holds, so uses guarded by the condition are fine.
int get(void);
int f(int x) {
  int c;
  if (x > 0 && (c = get()) == 1) return c + 1;
  return 0;
}
int main(void) { return f(0); }
