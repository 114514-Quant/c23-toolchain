// FEATURES: pp.va-opt pp.nested-calls
// MODE: pp
// The pp-tokens of a __VA_OPT__ are expanded as the replacement list of
// the current macro when the variable arguments are not empty.
#define DOUBLE(x) ((x) * 2)
#define F(...) g(__VA_OPT__(DOUBLE(21)))
F()
F(1)
