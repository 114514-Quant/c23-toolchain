// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: statement with no effect
int main(void) {
  int x = 1;
  x = 2;
  (void)x;
  return x;
}
