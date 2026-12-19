// FEATURES: pp.line pp.predef-file-line
// MODE: pp
// ORACLE: any
int a = __LINE__;
#line 50
int b = __LINE__;
#line 60 "line_pp.c"
int c = __LINE__;
const char *f = __FILE__;
