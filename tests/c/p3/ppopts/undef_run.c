// MODE: compile
// CFLAGS: -undef
// ORACLE: gcc
// FEATURES: pp.predef-std pp.undef
// -undef keeps the standard macros (__STDC__ et al.) but drops the system and
// GNU predefines (__linux__, __GNUC__). Tested in compile mode (-c) because
// gcc's linker driver breaks _start when -undef is passed at link time.
#if defined(__linux__) || defined(__GNUC__) || !defined(__STDC__) \
    || !defined(__STDC_VERSION__) || !defined(__STDC_HOSTED__)
#error "-undef macro set mismatch"
#endif
int main(void) { return 0; }
