// FEATURES: pp.va-opt
// MODE: pp
// __VA_OPT__ expands to its content only when the variable arguments are
// present.
#define F(x, ...) g(x __VA_OPT__(,) __VA_ARGS__)
F(1)
F(1, 2)
F(1, 2, 3)
