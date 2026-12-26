/* ppline_hdr.h -- aux header for the __LINE__/__FILE__ use-site tests.
   The macros below are deliberately defined here (NOT in the including
   file) so that a wrong implementation reports this header's lines. */
#ifndef PPLINE_HDR_H
#define PPLINE_HDR_H

#define WHERE() __LINE__
#define WHAT() __FILE__

#endif /* !PPLINE_HDR_H */
