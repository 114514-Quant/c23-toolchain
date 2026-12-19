// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: shift count (>= width of type|negative) \[-Wshift-count-overflow\]
int main(void) { int x = 1 << 32; return x; }
