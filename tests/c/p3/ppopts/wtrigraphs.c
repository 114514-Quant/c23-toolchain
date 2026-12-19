// MODE: compile
// CFLAGS: -Wtrigraphs
// ORACLE: gcc
// FEATURES: lang.diag.options
// -Wtrigraphs: GCC warns for trigraph sequences that phase 1 would replace,
// inside code and inside string literals alike.
// DIAG: warning: .*trigraph \?\?= ignored \[-Wtrigraphs\]
// DIAG: warning: .*trigraph \?\?/ ignored \[-Wtrigraphs\]
// DIAG: warning: .*trigraph \?\?! ignored \[-Wtrigraphs\]
#if 0
??=
#endif
const char *s = "??=";
const char *t = "??/";
const char *u = "a??!b";
int x;
