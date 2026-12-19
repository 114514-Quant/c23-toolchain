// FEATURES: libc.stdio.EOF libc.stdio.BUFSIZ libc.stdio.FOPEN_MAX libc.stdio.TMP_MAX libc.stdio.L_tmpnam libc.stdio.FILENAME_MAX libc.stdio.SEEK_SET libc.stdio.SEEK_CUR libc.stdio.SEEK_END libc.stdio._IOFBF libc.stdio._IOLBF libc.stdio._IONBF libc.stdio.stdin libc.stdio.stdout libc.stdio.stderr libc.stdio.FILE libc.stdio.fpos_t
#include <stdio.h>
int main(void) {
  /* EOF is a negative int */
  if (EOF >= 0) return 1;
  /* implementation limits */
  if (BUFSIZ < 256) return 2;
  if (FOPEN_MAX < 8) return 3;
  if (TMP_MAX < 25) return 4;
  if (L_tmpnam < 1) return 5;
  if (FILENAME_MAX < 1) return 6;
  /* the three seek origins have distinct values */
  if (SEEK_SET == SEEK_CUR || SEEK_SET == SEEK_END || SEEK_CUR == SEEK_END) return 7;
  /* the three buffering modes have distinct values */
  if (_IOFBF == _IOLBF || _IOFBF == _IONBF || _IOLBF == _IONBF) return 8;
  /* the standard streams exist */
  if (stdin == NULL || stdout == NULL || stderr == NULL) return 9;
  /* FILE and fpos_t are complete object types */
  FILE *f = tmpfile();
  if (f == NULL) return 10;
  fpos_t pos;
  if (fgetpos(f, &pos) != 0) return 11;
  if (fsetpos(f, &pos) != 0) return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
