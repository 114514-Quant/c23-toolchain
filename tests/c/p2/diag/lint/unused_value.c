// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: statement with no effect \[-Wunused-value\]
int main(void) {
  int x = 1;
  x;
  return x;
}
