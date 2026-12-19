// FEATURES: pp.elifdef lang.diag.pedantic
// MODE: pp
// CFLAGS: -std=gnu11 -pedantic
// DIAG: before C23 is a GCC extension
#define B
int y =
#ifdef A
  1
#elifdef B
  2
#endif
;
