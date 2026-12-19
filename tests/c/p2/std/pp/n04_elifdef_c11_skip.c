// FEATURES: pp.elifdef
// MODE: pp
// CFLAGS: -std=c11
// In strict ISO C11/C17 `#elifdef` is not a directive (gcc 13): in a skipped group it is
// silently ignored, so this branch is never selected (gcc -std=c11 -E gives `int y = ;`).
#define B
int y =
#ifdef A
  1
#elifdef B
  2
#endif
;
