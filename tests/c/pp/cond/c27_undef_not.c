// FEATURES: pp.if
// EXIT: 3
#if !UNDEFINED_XYZ
int main(void) { return 3; }
#else
int main(void) { return 1; }
#endif
