// FEATURES: lang.stmt.switch lang.diag.warning lang.std.gnu-ext-pre23
// MODE: run
// ORACLE: gcc
// EXIT: 13
// Reverse order of empty-below-single: case 5 ... 4: first, then case 4:.
int f(int x) {
  switch (x) {
  case 5 ... 4:
    return 2;
  case 4:
    return 1;
  default:
    return 3;
  }
}
int main(void) { return f(4) * 10 + f(9); }
