// MODE: compile-fail
// CFLAGS: -include nosuch_header.h
// ORACLE: gcc
// FEATURES: pp.include-quote
int main(void) { return 0; }

