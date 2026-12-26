// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 12
// Dispatch on an unsigned type with a range at the top of the value space.
int f(unsigned x) {
  switch (x) {
  case 4294967294u ... 4294967295u: return 1;
  case 1 ... 3: return 2;
  default: return 0;
  }
}
int main(void) {
  return f(4294967295u) * 10 + f(2) + f(4);
}
