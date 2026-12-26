// MODE: compile
// CFLAGS: -H
// ORACLE: gcc
// FEATURES: pp.include-quote lang.diag.options
// -H lists each included header on stderr, one dot per include level
// (first-level include = one dot); the main file is not listed.
// DIAG: ^\. .*h1\.h$
// DIAG: ^\.\. .*h2\.h$
// NODIAG: h_out\.c
#include "h1.h"
int v = HV1 + HV2;
