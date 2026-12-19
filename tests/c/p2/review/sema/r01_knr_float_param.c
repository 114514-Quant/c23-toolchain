// FEATURES: lang.std.knr-def lang.type.promotion lang.func.prototype-conv
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A parameter declared `float` in a K&R definition keeps the float object in the
// body, but the unprototyped function type takes the default-promoted (double)
// parameter, so the caller passes a double and the callee must convert it back to
// float (C11 6.9.1p10, 6.5.2.2p6 default argument promotions).
int f(x) float x; { return x == 1.5f; }
int g(x) float x; { return (int)(x * 10) == 27; }
int main(void) {
  if (f(1.5f) != 1) return 1;
  if (g(2.75f) != 1) return 2;
  return 0;
}
