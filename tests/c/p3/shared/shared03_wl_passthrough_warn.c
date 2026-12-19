// FEATURES: lang.diag.options
// MODE: compile
// CFLAGS: -shared -fPIC -Wl,--export-dynamic
// DIAG: pass-through option '-Wl,--export-dynamic' is not supported and was ignored
// ORACLE: none
// Other -Wl, options warn as before (pass-through is not supported).
int f(void) {
  return 7;
}
