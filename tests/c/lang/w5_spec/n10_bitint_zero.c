// FEATURES: lang.type.bitint
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.2p6: the bit width N of _BitInt(N) shall be greater than 0
int main(void) {
  _BitInt(0) x = 0wb; /* constraint violation: N = 0 */
  return (int)x;
}
