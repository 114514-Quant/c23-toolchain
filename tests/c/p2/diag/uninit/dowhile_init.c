// FEATURES: lang.diag.uninitialized
// MODE: compile
// CFLAGS: -Wall -O2
// NODIAG: uninitialized
// A do-while body always runs at least once, so a variable assigned at
// the top of the body is definitely initialized afterwards.
int f(int c) {
  int x;
  do {
    x = 1;
  } while (c);
  return x;
}
int main(void) { return f(0) - 1; }
