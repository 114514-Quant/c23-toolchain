// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: shift count is negative .*-Wshift-count-negative
// A negative shift count is diagnosed by default (-Wshift-count-negative is in
// the onByDefault group), also when the negative constant comes from a unary
// minus or from folded constant arithmetic.
int f(int y) {
  int x = 1 << -1;
  return x + (y >> -1);
}
