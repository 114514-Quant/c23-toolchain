/* <ctype.h> implementation — character classification and case mapping.
 *
 * Only the "C" locale exists in this library (docs/DESIGN.md §2), so the
 * classification tables are fixed: exactly the 7-bit ASCII characters are
 * classified, and case mapping is the ASCII A-Z / a-z shift.
 *
 * The narrow functions accept int arguments representable as unsigned char
 * (0..255) or EOF; values outside that set are undefined by C23, but this
 * implementation still handles them harmlessly (EOF and 128..255 classify as
 * "none of the above" and map to themselves), which is what the tests check.
 */
#include <ctype.h>

int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isalpha(int c) { return islower(c) || isupper(c); }
int isblank(int c) { return c == ' ' || c == '\t'; }
int iscntrl(int c) { return (c >= 0 && c < 0x20) || c == 0x7F; }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isgraph(int c) { return c > 0x20 && c < 0x7F; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isprint(int c) { return c >= 0x20 && c < 0x7F; }
int ispunct(int c) { return isgraph(c) && !isalnum(c); }
int isspace(int c) { return c == ' ' || (c >= 0x09 && c <= 0x0D); }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int isxdigit(int c) {
  return isdigit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

int tolower(int c) { return isupper(c) ? c - 'A' + 'a' : c; }
int toupper(int c) { return islower(c) ? c - 'a' + 'A' : c; }
