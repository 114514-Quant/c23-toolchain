// FEATURES: lang.stmt.switch lang.diag.warning lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 50
// An empty range warns but still compiles: statements after it keep working, and
// the preceding label falls through into its body in sequence (GCC: x=4 returns 5).
int f(int x) {
  switch (x) {
  case 4: x++;
  case 9 ... 8: return x;
  default: return 0;
  }
}
int main(void) { return f(4) * 10 + f(3); }
