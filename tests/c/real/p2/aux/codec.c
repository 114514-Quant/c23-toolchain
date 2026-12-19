/* codec.c - base64, hex and RLE codecs. */
#include "codec.h"

static const char kB64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t b64_encoded_len(size_t in_len) {
  size_t rem = in_len % 3;
  return in_len / 3 * 4 + (rem ? 4 : 0);
}

int b64_encode(const uint8_t *in, size_t in_len, char *out, size_t out_cap,
               size_t *out_len) {
  size_t need = b64_encoded_len(in_len);
  size_t o = 0, i = 0;

  if (need > out_cap)
    return CODEC_ERR_SPACE;
  while (i + 3 <= in_len) {
    uint32_t v = (uint32_t)in[i] << 16 | (uint32_t)in[i + 1] << 8 | in[i + 2];
    out[o++] = kB64[v >> 18 & 63];
    out[o++] = kB64[v >> 12 & 63];
    out[o++] = kB64[v >> 6 & 63];
    out[o++] = kB64[v & 63];
    i += 3;
  }
  if (in_len - i == 1) {
    uint32_t v = (uint32_t)in[i] << 16;
    out[o++] = kB64[v >> 18 & 63];
    out[o++] = kB64[v >> 12 & 63];
    out[o++] = '=';
    out[o++] = '=';
  } else if (in_len - i == 2) {
    uint32_t v = (uint32_t)in[i] << 16 | (uint32_t)in[i + 1] << 8;
    out[o++] = kB64[v >> 18 & 63];
    out[o++] = kB64[v >> 12 & 63];
    out[o++] = kB64[v >> 6 & 63];
    out[o++] = '=';
  }
  *out_len = o;
  return CODEC_OK;
}

static int b64_value(char c) {
  if (c >= 'A' && c <= 'Z')
    return c - 'A';
  if (c >= 'a' && c <= 'z')
    return c - 'a' + 26;
  if (c >= '0' && c <= '9')
    return c - '0' + 52;
  if (c == '+')
    return 62;
  if (c == '/')
    return 63;
  return -1;
}

int b64_decode(const char *in, size_t in_len, unsigned char *out,
               size_t out_cap, size_t *out_len, size_t *err_pos) {
  uint32_t acc = 0;
  int bits = 0, seen_pad = 0;
  size_t o = 0;

  *out_len = 0;
  if (in_len % 4 != 0) {
    *err_pos = in_len;
    return CODEC_ERR_LEN;
  }
  for (size_t i = 0; i < in_len; i++) {
    char c = in[i];
    int v;

    if (c == '=') {
      seen_pad = 1;
      continue;
    }
    if (seen_pad) {
      *err_pos = i;
      return CODEC_ERR_PAD;
    }
    v = b64_value(c);
    if (v < 0) {
      *err_pos = i;
      return CODEC_ERR_CHAR;
    }
    acc = acc << 6 | (uint32_t)v;
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (o >= out_cap) {
        *err_pos = i;
        return CODEC_ERR_SPACE;
      }
      out[o++] = (unsigned char)(acc >> bits & 0xff);
    }
  }
  *out_len = o;
  return CODEC_OK;
}

int hex_encode(const uint8_t *in, size_t in_len, char *out, size_t out_cap,
               size_t *out_len) {
  static const char kHex[] = "0123456789abcdef";
  if (in_len * 2 > out_cap)
    return CODEC_ERR_SPACE;
  for (size_t i = 0; i < in_len; i++) {
    out[i * 2] = kHex[in[i] >> 4];
    out[i * 2 + 1] = kHex[in[i] & 15];
  }
  *out_len = in_len * 2;
  return 0;
}

static int hex_value(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

int hex_decode(const char *in, size_t in_len, uint8_t *out, size_t out_cap,
               size_t *out_len, size_t *err_pos) {
  if (in_len % 2 != 0) {
    *err_pos = in_len;
    return CODEC_ERR_LEN;
  }
  for (size_t i = 0; i < in_len; i += 2) {
    int hi = hex_value(in[i]), lo = hex_value(in[i + 1]);
    if (hi < 0) {
      *err_pos = i;
      return CODEC_ERR_CHAR;
    }
    if (lo < 0) {
      *err_pos = i + 1;
      return CODEC_ERR_CHAR;
    }
    if (i / 2 >= out_cap) {
      *err_pos = i;
      return CODEC_ERR_SPACE;
    }
    out[i / 2] = (uint8_t)(hi << 4 | lo);
  }
  *out_len = in_len / 2;
  return 0;
}

int rle_encode(const uint8_t *in, size_t in_len, uint8_t *out,
               size_t out_cap, size_t *out_len) {
  size_t o = 0, i = 0;

  while (i < in_len) {
    uint8_t v = in[i];
    int run = 1;
    while (run < 255 && i + (size_t)run < in_len && in[i + (size_t)run] == v)
      run++;
    if (o + 2 > out_cap)
      return CODEC_ERR_SPACE;
    out[o++] = (uint8_t)run;
    out[o++] = v;
    i += (size_t)run;
  }
  *out_len = o;
  return 0;
}

int rle_decode(const uint8_t *in, size_t in_len, uint8_t *out,
               size_t out_cap, size_t *out_len, size_t *err_pos) {
  size_t i = 0, o = 0;

  *out_len = 0;
  if (in_len % 2 != 0) {
    *err_pos = in_len;
    return CODEC_ERR_LEN;
  }
  while (i < in_len) {
    if (in[i] == 0) {
      *err_pos = i;
      return CODEC_ERR_LEN;
    }
    if (out_cap - o < in[i]) {
      *err_pos = i;
      return CODEC_ERR_SPACE;
    }
    for (int k = 0; k < in[i]; k++)
      out[o++] = in[i + 1];
    i += 2;
  }
  *out_len = o;
  return 0;
}
