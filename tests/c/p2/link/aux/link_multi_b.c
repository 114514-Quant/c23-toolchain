const char greeting[] = "hi";
int scratch[16];
static int total = 0;
int accumulate(int v) { total += v; return total; }
