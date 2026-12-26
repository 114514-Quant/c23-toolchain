// FEATURES: pp.stringize pp.rescan
// MODE: pp
// The operand of # is not expanded; routing the argument through another
// macro invocation expands it first.
#define TAU 6
#define S(x) # x
#define S2(x) S(x)
const char *a = S(TAU);
const char *b = S2(TAU);
