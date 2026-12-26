// FEATURES: pp.paste
// MODE: pp
// A ## need not sit between two parameters; one side may be an ordinary
// pp-token of the replacement list.
#define SUFFIX(x) x ## t
#define PRE(x) un ## x
SUFFIX(in) a;
PRE(signed) b;
