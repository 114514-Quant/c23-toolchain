// FEATURES: lang.std.gnu-ext-pre23
// ORACLE: gcc
// MODE: compile
// CFLAGS: -std=gnu11
// GCC accepts `case lo ... hi` silently in GNU modes; so must we.
int f(int x) {
  switch (x) {
  case 1 ... 5: return 0;
  default: return 1;
  }
}
int main(void) { return f(3); }
