// FEATURES: pp.line pp.func-macro pp.predef-file-line
// MODE: pp
// -E output: __LINE__ written directly in a macro argument is replaced at
// the argument's own line, before macro expansion sees it.
#define TAKE(x) (x)
int a = TAKE(__LINE__);
int b = TAKE(
    __LINE__);
