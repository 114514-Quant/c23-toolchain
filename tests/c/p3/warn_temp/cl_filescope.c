// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: \.Lcl
// File-scope compound literal: static storage, one unnamed object per occurrence.
const int *g = (const int[]){9, 8};
int main(void) { return g[0] + g[1] - 17; }
