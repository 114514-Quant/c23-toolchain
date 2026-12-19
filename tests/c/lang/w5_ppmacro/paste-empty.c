// FEATURES: pp.paste pp.empty-args
// MODE: pp
// Pasting with an empty argument leaves the other operand unchanged; pasting
// two empty arguments produces no token.
#define J(a, b) < a ## b >
J(1, )
J(, 2)
J(, )
