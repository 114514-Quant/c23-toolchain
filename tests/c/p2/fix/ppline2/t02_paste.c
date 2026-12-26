// FEATURES: pp.func-macro pp.predef-file-line
// MODE: pp
// ORACLE: gcc
// -E: ## pastes the UNEXPANDED operands, so a builtin keeps its spelling; an
// indirect invocation pre-expands its arguments first, so XCAT(w,__LINE__)
// pastes the line NUMBER (gcc 13).
#define CAT(a,b) a##b
#define XCAT(a,b) CAT(a,b)
int CAT(v,__LINE__) = 1;
int CAT(__LINE__,x) = 2;
int XCAT(w,__LINE__) = 3;
