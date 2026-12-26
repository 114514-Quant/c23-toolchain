// FEATURES: pp.std-examples pp.va-opt pp.va-args
// MODE: pp
// C23 6.10.4.1 EXAMPLE 2 (first part): F/G/SDEF with __VA_OPT__; F(EMP)
// drops the comma because a hypothetical substitution of __VA_ARGS__ (EMP)
// yields no pp-tokens.
#define F(...) f(0 __VA_OPT__(,) __VA_ARGS__)
#define G(X, ...) f(0, X __VA_OPT__(,) __VA_ARGS__)
#define SDEF(sname, ...) S sname __VA_OPT__(= { __VA_ARGS__ })
#define EMP
F(a, b, c)
F()
F(EMP)
G(a, b, c)
G(a,)
G(a)
SDEF(foo);
SDEF(bar, 1, 2);
