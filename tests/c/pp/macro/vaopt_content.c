// FEATURES: pp.va-opt
// MODE: pp
// __VA_OPT__ may carry real content, not just a comma.
#define F(...) g(0 __VA_OPT__(+ 42))
F()
F(1)
