// FEATURES: pp.obj-macro pp.rescan
// MODE: pp
// An object-like macro whose expansion ends in its own name is replaced
// once; the rescan does not replace the name again.
#define X X + 1
int v = X;
