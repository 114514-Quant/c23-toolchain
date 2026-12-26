// FEATURES: pp.elifdef pp.if
// MODE: pp
// ORACLE: any
#define B
int x =
#ifdef A
  #ifdef B
  1
  #else
  2
  #endif
#elifdef B
  3
#else
  4
#endif
;
