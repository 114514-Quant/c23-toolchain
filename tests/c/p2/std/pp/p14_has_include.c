// FEATURES: pp.has-include
// MODE: pp
// ORACLE: any
#include "aux/inc_a.h"
#if defined __has_include
int q = 1;
#endif
#if __has_include("aux/inc_a.h")
int r = AUX_A;
#endif
#if __has_include("aux/no_such_header.h")
int s = 1;
#else
int s = 2;
#endif
