// FEATURES: pp.va-opt
// MODE: pp
// __VA_OPT__ may contain parameter references and macro invocations, which
// are expanded when the variable arguments are present.
#define M 9
#define F(x, ...) x __VA_OPT__(+ M + x)
F(1)
F(1, 2)
