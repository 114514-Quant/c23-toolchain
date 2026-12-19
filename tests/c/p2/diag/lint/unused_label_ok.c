// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// NODIAG: defined but not used
int main(void) {
  int i = 0;
  top:
  if (i < 3) { i++; goto top; }
  return i;
}
