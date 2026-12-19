// FEATURES: pp.paste
// MODE: compile-fail
// C23 6.10.5.3: a ## shall not occur at the end of a macro definition's
// replacement list, even in an object-like macro.
#define V 1 ##
int n;
