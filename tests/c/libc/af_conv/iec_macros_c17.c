/* Annex F conformance macros under -std=c17 (ELEC-500 MAN116): __STDC_IEC_559__ is 1 (C17 Annex F,
   same implementation), __STDC_IEC_60559_BFP__ and __STDC_IEC_60559_DFP__ are C23-only and must not
   be defined.  No oracle: glibc's stdc-predef.h defines __STDC_IEC_60559_BFP__ for gcc in every mode. */
// FEATURES: pp.predef-std
// CFLAGS: -std=c17
// ORACLE: none
#if !defined(__STDC_IEC_559__) || __STDC_IEC_559__ != 1
#error "__STDC_IEC_559__ must be 1 in C17"
#endif
#ifdef __STDC_IEC_60559_BFP__
#error "__STDC_IEC_60559_BFP__ is C23-only"
#endif
#ifdef __STDC_IEC_60559_DFP__
#error "__STDC_IEC_60559_DFP__ is C23-only"
#endif
#if __STDC_VERSION__ != 201710L
#error "expected -std=c17"
#endif
int main(void) { return 0; }
