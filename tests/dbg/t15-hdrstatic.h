/* Header for t15-hdrstatic.c: a function with a block-scope static local,
   defined in a header.  The main file defines another function AFTER the
   include, so its line numbers overlap this function's line range -- the
   static's owner must be found by file AND line. */
static int hcount(void)
{
  static int hits = 0;
  return ++hits;
}
