static int state = 100;
static int bumped = 0;
int other_state(void) { bumped++; state += bumped; return state; }
