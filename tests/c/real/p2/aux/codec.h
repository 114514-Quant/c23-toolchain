/* codec.h - base64 / hex / RLE codecs with strict validation.
 *
 * All decoders report the byte offset where validation failed, so the
 * caller can print precise error positions.  Encoders never allocate:
 * callers pass fixed buffers and check the returned length.
 */
#ifndef CODEC_H
#define CODEC_H

#include <stddef.h>
#include <stdint.h>

/* Return codes shared by every decoder. */
enum {
  CODEC_OK = 0,
  CODEC_ERR_CHAR = -1,         /* character not in the alphabet */
  CODEC_ERR_LEN = -2,          /* length not a multiple of the unit */
  CODEC_ERR_PAD = -3,          /* bad '=' placement */
  CODEC_ERR_SPACE = -4         /* output buffer too small */
};

/* Base64 (RFC 4648, with padding).  *out_len is always set on CODEC_OK;
 * on error, *err_pos holds the offending input index. */
int b64_encode(const uint8_t *in, size_t in_len, char *out, size_t out_cap,
               size_t *out_len);
int b64_decode(const char *in, size_t in_len, unsigned char *out,
               size_t out_cap, size_t *out_len, size_t *err_pos);

/* Lowercase hex, no separators. */
int hex_encode(const uint8_t *in, size_t in_len, char *out, size_t out_cap,
               size_t *out_len);
int hex_decode(const char *in, size_t in_len, uint8_t *out, size_t out_cap,
               size_t *out_len, size_t *err_pos);

/* Run-length encoding over bytes: pairs (count, value) with count in
 * [1, 255].  A run longer than 255 is split. */
int rle_encode(const uint8_t *in, size_t in_len, uint8_t *out,
               size_t out_cap, size_t *out_len);
int rle_decode(const uint8_t *in, size_t in_len, uint8_t *out,
               size_t out_cap, size_t *out_len, size_t *err_pos);

/* Number of base64 bytes needed for in_len raw bytes (with padding). */
size_t b64_encoded_len(size_t in_len);

#endif
