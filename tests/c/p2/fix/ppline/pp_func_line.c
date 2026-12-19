// FEATURES: pp.line pp.predef-file-line
// MODE: pp
// ORACLE: any
// -E output: __LINE__ in a function-like macro replacement list expands to
// the invocation line; nested macros inherit the outermost call's line; a
// call spanning lines reports the macro name's line (gcc; clang: closing paren).
#define W() __LINE__
#define N() W()
#define NN() N()
int a = W();
int b = N();
int c = NN();
int d = W(
    );
