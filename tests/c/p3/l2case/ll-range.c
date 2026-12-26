// FEATURES: lang.stmt.switch lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: run
// EXIT: 120
// Case ranges on long long, including a negative range below INT_MIN.
int f(long long x) {
  switch (x) {
  case -4000000000LL ... -3999999990LL: return 1;
  case 10000000000LL ... 10000000005LL: return 2;
  default: return 0;
  }
}
int main(void) {
  return f(-3999999995LL) * 100 + f(10000000003LL) * 10 + f(5);
}
