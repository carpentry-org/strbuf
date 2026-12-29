#ifndef CARP_STRBUF_H
#define CARP_STRBUF_H

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <inttypes.h>

#define STRBUF_DEFAULT_CAP 256

typedef struct {
  char* data;
  int len;
  int cap;
} StringBuf;

__attribute__((noreturn)) static void strbuf_fail(const char* reason) {
  fprintf(stderr, "StringBuf: %s\n", reason);
  abort();
}

static void* strbuf_checked(void* data) {
  if (!data) strbuf_fail("out of memory");
  return data;
}

/* The capacity for `extra` bytes after `len`, or -1 if they don't fit */
static int strbuf_new_cap(int len, size_t extra) {
  if (extra > (size_t)(INT_MAX - len)) return -1;
  size_t new_cap = (len + extra) * 2;
  if (new_cap < STRBUF_DEFAULT_CAP) return STRBUF_DEFAULT_CAP;
  return new_cap > INT_MAX ? INT_MAX : (int)new_cap;
}

/* Ensure at least `extra` bytes of free space */
static void strbuf_grow(StringBuf* sb, size_t extra) {
  if (extra > (size_t)(sb->cap - sb->len)) {
    int new_cap = strbuf_new_cap(sb->len, extra);
    if (new_cap < 0) strbuf_fail("a buffer holds at most 2147483647 bytes");
    sb->data = strbuf_checked(CARP_REALLOC(sb->data, new_cap));
    sb->cap = new_cap;
  }
}

StringBuf StringBuf_create() {
  StringBuf sb;
  sb.data = strbuf_checked(CARP_MALLOC(STRBUF_DEFAULT_CAP));
  sb.len = 0;
  sb.cap = STRBUF_DEFAULT_CAP;
  return sb;
}

StringBuf StringBuf_with_MINUS_capacity(int cap) {
  StringBuf sb;
  sb.data = strbuf_checked(CARP_MALLOC(cap > 0 ? cap : STRBUF_DEFAULT_CAP));
  sb.len = 0;
  sb.cap = cap > 0 ? cap : STRBUF_DEFAULT_CAP;
  return sb;
}

void StringBuf_append_MINUS_str(StringBuf* sb, String* s) {
  size_t slen = strlen(*s);
  strbuf_grow(sb, slen);
  memcpy(sb->data + sb->len, *s, slen);
  sb->len += slen;
}

void StringBuf_append_MINUS_char(StringBuf* sb, char c) {
  strbuf_grow(sb, 1);
  sb->data[sb->len++] = c;
}

void StringBuf_append_MINUS_bytes(StringBuf* sb, Array* bytes) {
  strbuf_grow(sb, bytes->len);
  memcpy(sb->data + sb->len, bytes->data, bytes->len);
  sb->len += bytes->len;
}

void StringBuf_append_MINUS_int(StringBuf* sb, int n) {
  char tmp[24];
  int slen = snprintf(tmp, sizeof(tmp), "%d", n);
  strbuf_grow(sb, slen);
  memcpy(sb->data + sb->len, tmp, slen);
  sb->len += slen;
}

void StringBuf_append_MINUS_double(StringBuf* sb, double n) {
  char tmp[64];
  int slen = snprintf(tmp, sizeof(tmp), "%g", n);
  strbuf_grow(sb, slen);
  memcpy(sb->data + sb->len, tmp, slen);
  sb->len += slen;
}

void StringBuf_append_MINUS_long(StringBuf* sb, Long n) {
  char tmp[24];
  int slen = snprintf(tmp, sizeof(tmp), "%" PRId64, n);
  strbuf_grow(sb, slen);
  memcpy(sb->data + sb->len, tmp, slen);
  sb->len += slen;
}

void StringBuf_append_MINUS_float(StringBuf* sb, float n) {
  char tmp[64];
  int slen = snprintf(tmp, sizeof(tmp), "%g", (double)n);
  strbuf_grow(sb, slen);
  memcpy(sb->data + sb->len, tmp, slen);
  sb->len += slen;
}

void StringBuf_append_MINUS_bool(StringBuf* sb, bool b) {
  if (b) {
    strbuf_grow(sb, 4);
    memcpy(sb->data + sb->len, "true", 4);
    sb->len += 4;
  } else {
    strbuf_grow(sb, 5);
    memcpy(sb->data + sb->len, "false", 5);
    sb->len += 5;
  }
}

void StringBuf_append_MINUS_crlf(StringBuf* sb) {
  strbuf_grow(sb, 2);
  sb->data[sb->len++] = '\r';
  sb->data[sb->len++] = '\n';
}

int StringBuf_length(StringBuf* sb) {
  return sb->len;
}

/* Returns an owned String, consuming the buffer contents.
   The StringBuf is reset to empty but keeps its allocation. */
String StringBuf_to_MINUS_string(StringBuf* sb) {
  String s = strbuf_checked(CARP_MALLOC((size_t)sb->len + 1));
  memcpy(s, sb->data, sb->len);
  s[sb->len] = '\0';
  sb->len = 0;
  return s;
}

/* Returns a copy as String without modifying the buffer. */
String StringBuf_str(StringBuf* sb) {
  String s = strbuf_checked(CARP_MALLOC((size_t)sb->len + 1));
  memcpy(s, sb->data, sb->len);
  s[sb->len] = '\0';
  return s;
}

/* Consumes the buffer and hands its allocation over to the returned String.
   No copy is made and nothing is freed: the String owns the memory now. */
String StringBuf_into_MINUS_string(StringBuf sb) {
  strbuf_grow(&sb, 1);
  sb.data[sb.len] = '\0';
  return sb.data;
}

void StringBuf_clear(StringBuf* sb) {
  sb->len = 0;
}

void StringBuf_delete(StringBuf sb) {
  if (sb.data) CARP_FREE(sb.data);
}

StringBuf StringBuf_copy(StringBuf* sb) {
  StringBuf c;
  c.cap = sb->cap;
  c.len = sb->len;
  c.data = strbuf_checked(CARP_MALLOC(c.cap));
  memcpy(c.data, sb->data, c.len);
  return c;
}

#endif
