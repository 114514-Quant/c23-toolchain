// FEATURES: pp.va-args
// MODE: pp
// __VA_ARGS__ collects every argument after the named parameters, including
// an empty one for a trailing comma.
#define F(a, ...) [ a | __VA_ARGS__ ]
F(1)
F(1, 2, 3)
F(1, )
