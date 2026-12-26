// FEATURES: lang.type.bitint lang.stmt.switch
// ORACLE: clang
// MODE: run
// EXIT: 123
/* Case ranges on a wide _BitInt(128) controlling expression. */
int f(_BitInt(128) v) {
  switch (v) {
  case -10 ... -1: return 1;
  case 0 ... 100: return 2;
  case 0x123456789abcdef0123456789abcdefwb ... 0x123456789abcdef0123456789abcdf0wb: return 3;
  default: return 0;
  }
}
int main(void) {
  return f(-5) * 100 + f(50) * 10 + f(0x123456789abcdef0123456789abcdefwb) + f(1000);
}
