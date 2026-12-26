// FEATURES: lang.gnu.builtins
// MODE: compile-fail
// ORACLE: none
// DIAG: non-negative integer constant
// __builtin_frame_address requires a non-negative integer constant level.
void *f(void) { return __builtin_frame_address(-1); }
