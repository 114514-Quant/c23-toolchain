// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// Every switch arm (including default) assigns the variable, so the use
// after the switch is fine.
int f(int c) {
  int x;
  switch (c) {
  case 0:
    x = 1;
    break;
  case 1:
    x = 2;
    break;
  default:
    x = 3;
    break;
  }
  return x;
}
int main(void) { return f(5) - 3; }
