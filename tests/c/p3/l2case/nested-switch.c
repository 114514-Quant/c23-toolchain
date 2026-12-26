// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 132
// Case ranges in nested switches: the inner switch's ranges belong to it.
int f(int x, int y) {
  switch (x) {
  case 1 ... 3:
    switch (y) {
    case 1 ... 2: return 1;
    default: return 2;
    }
  case 4 ... 6: return 3;
  default: return 4;
  }
}
int main(void) {
  return f(2, 2) * 100 + f(5, 9) * 10 + f(2, 9);
}
