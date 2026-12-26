// FEATURES: lang.type.compat
// MODE: run
// C23: int() declares int(void); compatible with the definition in aux
// FILES: aux/fn.c
int fn();
int main(void) { return fn() == 7 ? 0 : 1; }
