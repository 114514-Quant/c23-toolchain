// FEATURES: pp.digraph-hash pp.obj-macro pp.undef
// MODE: pp
// %: is the digraph for # in preprocessing directives.
%:define N 5
int a = N;
%:undef N
int b = N;
