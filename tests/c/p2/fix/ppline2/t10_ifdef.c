// FEATURES: pp.predef-file-line pp.predef-date-time
// MODE: pp
// ORACLE: gcc
// The dynamic builtins are "defined" for defined-expressions and for
// #ifdef/#ifndef (gcc 13).
#if !defined(__LINE__)
#error __LINE__ not defined
#endif
#if !defined __FILE__
#error __FILE__ not defined
#endif
#if !defined(__DATE__) || !defined(__TIME__)
#error date/time not defined
#endif
#ifdef __LINE__
int ifdef_line = 1;
#else
#error ifdef __LINE__ failed
#endif
#ifndef __FILE__
#error ifndef __FILE__ failed
#endif
int done = __LINE__;
