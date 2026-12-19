// FEATURES: lang.diag.multi-error lang.diag.syntax
// MODE: compile-fail
// DIAG: error: expected ';'
// DIAG: error: expected ';'
// Two missing semicolons at file scope: the parser recovers at each
// declaration start and reports both errors without cascading.
int a = 1
int b = 2
int c = 3;
int main(void) { return a + b + c; }
