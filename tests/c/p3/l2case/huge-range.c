// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 13
// A huge range (0...1000000, O(1) representation) next to a negative range.
int f(int x) {
  switch (x) {
  case -5 ... -2: return 1;
  case 0 ... 1000000: return 2;
  default: return 3;
  }
}
int main(void) {
  return f(-3) + f(0) + f(1000000) + f(-1) + f(1000001) + f(7);
}
