static int hidden = 100;
int read_aux(void) { return hidden; }
int bump_aux(void) { hidden += 5; return hidden; }
