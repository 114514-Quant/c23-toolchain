// FEATURES: pp.elifdef
// MODE: compile-fail
// CFLAGS: -std=c11
// DIAG: invalid preprocessing directive
// In strict ISO C11/C17 `#elifdef` is not a directive at all (gcc 13): in an active group it
// is an invalid preprocessing directive.
int z =
#ifdef A
  1
#else
#elifdef B
  2
#endif
;
