// Helper translation unit for t02_mixed_multi_tu.c (not a test itself).
static int counter = 5;
int get_val(void) { return counter; }
void bump(void) { counter += 1; }
int twice(x) int x; { return 2 * x; }
