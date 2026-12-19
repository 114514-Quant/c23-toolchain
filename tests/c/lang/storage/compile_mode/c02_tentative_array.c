// FEATURES: lang.decl.tentative
// MODE: compile
// Tentative array completed by a later declaration.
int arr[];
int arr[10];
int use(void) { return arr[0]; }
int main(void) { return use(); }
