// FEATURES: pp.stringize
// MODE: pp
// Stringizing multi-character punctuator spellings keeps them verbatim.
#define S(x) # x
const char *a = S(->);
const char *b = S(<<=);
const char *c = S(...);
const char *d = S(%);
