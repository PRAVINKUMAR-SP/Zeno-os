#ifndef ZENO_KSTRING_H
#define ZENO_KSTRING_H

#include <stdint.h>
#include <stddef.h>

size_t k_strlen(const char* s);
void   k_strcpy_2(char* dst, const char* src);
void   k_strncpy(char* dst, const char* src, size_t max_len);
void   k_strcat_2(char* dst, const char* src);
void   k_strncat(char* dst, const char* src, size_t max_len);
int    k_strcmp(const char* a, const char* b);
int    k_strncmp(const char* a, const char* b, size_t n);
int    k_strcasecmp_prefix(const char* s, const char* prefix);
const char* k_strcasestr(const char* haystack, const char* needle);
void   k_memset(void* dst, uint8_t val, size_t n);
void   k_memcpy(void* dst, const void* src, size_t n);

void   k_u64_to_str_2(uint64_t val, char* buf);
void   k_u64_to_str_len(uint64_t val, char* buf, size_t max_len);
void   k_hex16_to_str(uint16_t val, char* buf);
void   k_hex8_to_str(uint8_t val, char* buf);

#define _GET_STRCPY_MACRO(_1, _2, _3, NAME, ...) NAME
#define k_strcpy(...) _GET_STRCPY_MACRO(__VA_ARGS__, k_strncpy, k_strcpy_2)(__VA_ARGS__)

#define _GET_STRCAT_MACRO(_1, _2, _3, NAME, ...) NAME
#define k_strcat(...) _GET_STRCAT_MACRO(__VA_ARGS__, k_strncat, k_strcat_2)(__VA_ARGS__)

#define _GET_U64_MACRO(_1, _2, _3, NAME, ...) NAME
#define k_u64_to_str(...) _GET_U64_MACRO(__VA_ARGS__, k_u64_to_str_len, k_u64_to_str_2)(__VA_ARGS__)

#endif
