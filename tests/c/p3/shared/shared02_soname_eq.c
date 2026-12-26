// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -shared -fPIC -Wl,-soname=libfoo.so.1
// NODIAG: .
// ORACLE: none
// -Wl,-soname=NAME style (equals form) is accepted silently and becomes DT_SONAME.
int add3(int a, int b, int c) {
  return a + b + c;
}
