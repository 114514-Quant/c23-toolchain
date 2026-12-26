// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 120
// GNU case ranges over char: 'a'...'z' and '0'...'9' with a default.
int f(char c) {
  switch (c) {
  case 'a' ... 'z': return 1;
  case '0' ... '9': return 2;
  default: return 0;
  }
}
int main(void) {
  return f('q') * 100 + f('7') * 10 + f('#');
}
