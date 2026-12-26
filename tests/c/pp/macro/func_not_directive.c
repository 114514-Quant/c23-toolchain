// FEATURES: pp.rescan pp.obj-macro
// MODE: pp
// The completely macro-replaced token sequence is not processed as a
// preprocessing directive even if it resembles one.
#define HASH #
#define DEFINE HASH define N 10
int x; DEFINE int y;
