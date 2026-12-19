// FEATURES: pp.warning lang.diag.warning
// MODE: compile
// DIAG: warning: #warning .* \[-Wcpp\]
// #warning emits a warning by default; the compile still succeeds.
#warning "custom warning text"
int main(void) { return 0; }
