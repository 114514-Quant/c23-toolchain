static int secret(int x) { return x * 3; }
static int counter;
int call_secret(int x) { return secret(x); }
int ticks(void) { return ++counter; }
