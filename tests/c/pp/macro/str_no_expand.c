// FEATURES: pp.stringize pp.rescan
// MODE: pp
// The operand of # is not pre-expanded.
#define FOO bar
#define S(x) # x
const char *a = S(FOO);
