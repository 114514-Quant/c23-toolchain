// FEATURES: lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: unused variable 'inner'
int main(void) { int u = 0; { int inner = 5; } return u; }
