int counter = 100;
static int calls = 0;
int bump(void) { calls++; counter += 10; return calls; }
