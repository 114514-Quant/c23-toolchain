// FEATURES: lang.stmt.switch lang.stmt.switch-fallthrough lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 122
// Singles and ranges mixed, with fallthrough between adjacent labels.
int f(int x) {
  switch (x) {
  case 1:
  case 2 ... 4: return 1;
  case 5 ... 6:
  case 8: return 2;
  default: return 9;
  }
}
int main(void) {
  return f(3) * 100 + f(6) * 10 + f(8);
}
