// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// NODIAG: uninitialized
// volatile automatic variables are never reported (conservative: reads of
// volatile objects are side-effecting and the analysis must not fire).
int f(void) {
  volatile int x;
  return x;
}
int main(void) { return f() == 0; }
