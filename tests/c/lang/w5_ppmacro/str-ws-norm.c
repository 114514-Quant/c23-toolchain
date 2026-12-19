// FEATURES: pp.stringize
// MODE: pp
// Between the tokens of a stringized argument, each run of whitespace
// collapses to a single space; leading and trailing whitespace is deleted.
#define S(x) # x
const char *a = S(  a   b  );
const char *b = S(a		b);
const char *c = S(   x   );
const char *d = S(a
b);
