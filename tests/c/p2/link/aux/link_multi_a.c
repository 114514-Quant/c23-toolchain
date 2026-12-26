const int factor = 6;
int counter = 0;
static int table[4] = {1, 2, 3, 4};
int twice(int v) { counter++; return v * factor + table[0] - 1; }
