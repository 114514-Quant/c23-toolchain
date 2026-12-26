// FEATURES: pp.obj-macro pp.rescan
// MODE: pp
// A self-referential object-like macro is replaced once; the resulting
// occurrence of its own name is not replaced again.
#define S S
#define T (T)
int a = S; int b = T;
