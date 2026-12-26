// FEATURES: pp.va-args pp.stringize
// MODE: pp
#define S(...) #__VA_ARGS__
const char *a = S(1, 2, 3);
const char *b = S(x);
const char *c = S();
