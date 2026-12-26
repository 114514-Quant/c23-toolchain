/* ppline2_hdr.h -- aux header for the presumed-location tests.
   The macros are defined here (NOT in the including file) so that a wrong
   implementation reports this header's physical line instead of the
   including file's presumed line.  hdr_line/hdr_file pin the header's own
   __LINE__/__FILE__ values (t09 checks them). */
#ifndef PPLINE2_HDR_H
#define PPLINE2_HDR_H

#define WHERE() __LINE__
#define WHAT() __FILE__

static int hdr_line = __LINE__;
static const char *hdr_file = __FILE__;

#endif /* !PPLINE2_HDR_H */
