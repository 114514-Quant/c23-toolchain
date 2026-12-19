// FEATURES: pp.std-examples pp.va-opt pp.paste pp.stringize
// MODE: pp
// C23 6.10.4.1 EXAMPLE 2 (second part): placemarker tokens with __VA_OPT__.
// H3(,0): the placemarkers from X##X X##X are removed before stringization.
// H4(,1): the placemarker absorbs the '## b', leaving 'a b'.
// H5C(H5A()): empty expansion pastes a and b.
#define H2(X, Y, ...) __VA_OPT__(X ## Y,) __VA_ARGS__
#define H3(X, ...) #__VA_OPT__(X##X X##X)
#define H4(X, ...) __VA_OPT__(a X ## X) ## b
#define H5A(...) __VA_OPT__() /**/ __VA_OPT__()
#define H5B(X) a ## X ## b
#define H5C(X) H5B(X)
H2(a, b, c, d)
H2(, 1, 2, 3)
H3(, 0)
H4(, 1)
H5C(H5A())
