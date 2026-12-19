// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -shared -fPIC -lc -lm -lpthread -ldl -lrt
// NODIAG: .
// ORACLE: none
// -l options are accepted and ignored when making a shared object (there is no
// libc.a to link against; undefined references become dynamic imports).
int add3(int a, int b, int c) {
  return a + b + c;
}
