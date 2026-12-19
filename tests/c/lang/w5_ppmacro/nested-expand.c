// FEATURES: pp.rescan
// MODE: pp
// Macro invocations nested inside arguments are expanded before the outer
// macro's substitution, and the result is rescanned afterwards.
#define F(x) < x >
#define G(x) x
F(G(1))
F(F(2))
G(F(3))
