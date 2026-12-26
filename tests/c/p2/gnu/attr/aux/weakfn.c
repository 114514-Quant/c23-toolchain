__attribute__((weak)) int wf(void) { return 1; }
int call_weak(void) { return wf(); }
