// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 33
// Two consecutive case ranges: both must be collected and dispatchable.
int f(int x) {
  switch (x) {
  case 1 ... 2:
  case 4 ... 6: return 3;
  default: return 0;
  }
}
int main(void) {
  return f(1) * 10 + f(5) + f(3) * 100;
}
