// FEATURES: pp.stringize pp.func-macro
// MODE: pp
#define str(s) # s
const char *a = str(hello);
const char *b = str(x + y);
