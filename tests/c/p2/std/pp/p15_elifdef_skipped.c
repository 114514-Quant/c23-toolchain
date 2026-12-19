// FEATURES: pp.elifdef pp.if
// MODE: pp
// ORACLE: any
int t =
#if 1
  1
#elifdef UNDEFINED_MACRO
  2
#elifndef UNDEFINED_MACRO
  3
#endif
;
