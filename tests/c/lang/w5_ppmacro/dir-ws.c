// FEATURES: pp.stringize
// MODE: pp
// Whitespace around # and ## in a macro definition is not significant.
#define J(a, b)   a   ##   b
#define S(x) #   x
int v = J(x, 1);
const char *s = S(v);
