// FEATURES: pp.obj-macro pp.rescan
// MODE: pp
// Mutually referential macros: expansion stops when a name already being
// replaced is encountered again.
#define A B
#define B A
#define C1 B
int x = A; int y = C1;
