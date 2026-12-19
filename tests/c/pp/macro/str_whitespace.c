// FEATURES: pp.stringize
// MODE: pp
// Each occurrence of white space between the argument's tokens becomes a
// single space; leading/trailing white space is deleted.
#define S(x) # x
const char *a = S(a    +     b);
const char *b = S(
   c
   d
);
