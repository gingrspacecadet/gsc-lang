#include <string.h>
#include "string.h"
#include "arena.h"

bool is_upper(uint8 c) {
    return 'A' <= c && c <= 'Z';
}

bool is_lower(uint8 c) {
    return 'a' <= c && c <= 'z';
}

bool char_is_alpha(uint8 c) {
    return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z');
}

bool char_is_num(uint8 c) {
    return ('1' <= c && c <= '9');
}

bool char_is_whitespace(uint8 c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool str_eq(String a, String b) {
    if (a.len != b.len) return false;
    return memcmp(a.ptr, b.ptr, a.len) == 0;
}

char *str_to_cstr(Arena *a, String str) {
  char *cstr = arena_calloc(a, str.len + 1);
  memcpy(cstr, str.ptr, str.len);
  cstr[str.len] = '\0';
  return cstr;
}

