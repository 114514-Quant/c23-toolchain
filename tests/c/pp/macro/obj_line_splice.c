// FEATURES: pp.obj-macro
// MODE: pp
// A backslash-newline splice joins physical lines inside the replacement
// list; the macro is still one logical line.
#define LONG_ARG 1 + \
               2 + \
               3
int a = LONG_ARG;
