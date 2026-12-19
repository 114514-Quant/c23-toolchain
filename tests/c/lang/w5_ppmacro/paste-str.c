// FEATURES: pp.paste pp.empty-args
// MODE: pp
// Pasting a string literal with an empty argument leaves it unchanged; the
// result is still one string-literal pp-token.
#define J(a, b) a ## b
const char *s = J("ab", );
const char *t = J(, "cd");
