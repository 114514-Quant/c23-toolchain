// FEATURES: lang.stmt.switch lang.diag.warning lang.std.gnu-ext-pre23
// MODE: run
// ORACLE: gcc
// EXIT: 13
// A single case below an empty range is accepted (GCC 13.3): case 4: and
// case 5 ... 4: do not overlap, and the empty range body is unreachable.
int f(int x) {
  switch (x) {
  case 4:
    return 1;
  case 5 ... 4:
    return 2;
  default:
    return 3;
  }
}
int main(void) { return f(4) * 10 + f(9); }
