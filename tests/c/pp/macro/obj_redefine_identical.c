// FEATURES: pp.redefine pp.obj-macro
// MODE: pp
// Redefining a macro by an identical replacement list is allowed.
#define K 5
#define K 5
int a = K;
