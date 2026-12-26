// FEATURES: lang.diag.fallthrough
// MODE: compile
// CFLAGS: -Wimplicit-fallthrough
// DIAG: \[-Wimplicit-fallthrough\]
// A case that falls through to the next case without [[fallthrough]] is
// diagnosed.
int f(int x) {
  switch (x) {
  case 1:
    x = x + 1;
  case 2:
    return x;
  }
  return 0;
}
int main(void) { return f(1); }
