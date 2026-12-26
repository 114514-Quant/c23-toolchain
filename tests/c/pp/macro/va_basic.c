// FEATURES: pp.va-args
// MODE: pp
#define F(...) g(__VA_ARGS__)
F()
F(a)
F(a, b)
F(a, b, c)
