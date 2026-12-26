// FEATURES: pp.elifdef
// MODE: pp
// ORACLE: any
#define DEFINED_X
int v[] = {
#if 0
  1,
#elifndef DEFINED_X
  2,
#else
  3,
#endif
  9
};
