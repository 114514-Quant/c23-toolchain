// FEATURES: pp.stringize pp.empty-args
// MODE: pp
// The character string literal corresponding to an empty stringizing
// argument is "".
#define S(x) # x
const char *a = S();
