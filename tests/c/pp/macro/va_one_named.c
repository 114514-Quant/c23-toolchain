// FEATURES: pp.va-args
// MODE: pp
// Without __VA_OPT__ the comma before __VA_ARGS__ is literal: H(a) keeps
// the trailing comma in the replacement.
#define H(X, ...) h(X, __VA_ARGS__)
H(a)
H(a, b)
