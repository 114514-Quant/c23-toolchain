// FEATURES: pp.paste
// MODE: compile-fail
// ORACLE: any
#define PASTE(a, b) a##b
int x = PASTE(1, +);
