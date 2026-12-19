// FEATURES: pp.va-args pp.empty-args
// MODE: pp
// An empty variable-argument list yields no tokens for __VA_ARGS__.
#define F(...) [ __VA_ARGS__ ]
F()
F(a, b)
