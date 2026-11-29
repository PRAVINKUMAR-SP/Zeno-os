#include "kstring.h"

size_t k_strlen(const char* s) {
    if (!s) return 0;
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

void k_strcpy_2(char* dst, const char* src) {
    if (!dst) return;
    if (!src) { dst[0] = 0; return; }
    size_t i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

void k_strncpy(char* dst, const char* src, size_t max_len) {
    if (!dst || max_len == 0) return;
    if (!src) { dst[0] = 0; return; }
    size_t i = 0;
    while (src[i] && i + 1 < max_len) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

void k_strcat_2(char* dst, const char* src) {
    if (!dst || !src) return;
    size_t dlen = k_strlen(dst);
    size_t i = 0;
    while (src[i]) {
        dst[dlen + i] = src[i];
        i++;
    }
    dst[dlen + i] = 0;
}

void k_strncat(char* dst, const char* src, size_t max_len) {
    if (!dst || !src || max_len == 0) return;
    size_t dlen = k_strlen(dst);
    size_t i = 0;
    while (src[i] && dlen + i + 1 < max_len) {
        dst[dlen + i] = src[i];
        i++;
    }
    if (dlen + i < max_len) dst[dlen + i] = 0;
}

int k_strcmp(const char* a, const char* b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (*a && (*a == *b)) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

int k_strncmp(const char* a, const char* b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i] || a[i] == 0) return (unsigned char)a[i] - (unsigned char)b[i];
    }
    return 0;
}

static char to_lower(char c) {
    if (c >= 'A' && c <= 'Z') return (char)(c - 'A' + 'a');
    return c;
}

int k_strcasecmp_prefix(const char* s, const char* prefix) {
    if (!s || !prefix) return 0;
    while (*prefix) {
        if (to_lower(*s) != to_lower(*prefix)) return 0;
        s++;
        prefix++;
    }
    return 1;
}

const char* k_strcasestr(const char* haystack, const char* needle) {
    if (!haystack || !needle || !*needle) return haystack;
    size_t nlen = k_strlen(needle);
    for (size_t i = 0; haystack[i]; i++) {
        size_t j = 0;
        while (j < nlen && haystack[i + j] && to_lower(haystack[i + j]) == to_lower(needle[j])) j++;
        if (j == nlen) return &haystack[i];
    }
    return 0;
}

void k_memset(void* dst, uint8_t val, size_t n) {
    uint8_t* p = (uint8_t*)dst;
    for (size_t i = 0; i < n; i++) p[i] = val;
}

void k_memcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
}

void k_u64_to_str_2(uint64_t val, char* buf) {
    if (!buf) return;
    if (val == 0) { buf[0] = '0'; buf[1] = 0; return; }
    char tmp[24];
    int pos = 0;
    while (val > 0 && pos < 23) {
        tmp[pos++] = (char)('0' + (val % 10));
        val /= 10;
    }
    size_t out = 0;
    while (pos > 0) {
        buf[out++] = tmp[--pos];
    }
    buf[out] = 0;
}

void k_u64_to_str_len(uint64_t val, char* buf, size_t max_len) {
    if (!buf || max_len < 2) return;
    if (val == 0) { buf[0] = '0'; buf[1] = 0; return; }
    char tmp[24];
    int pos = 0;
    while (val > 0 && pos < 23) {
        tmp[pos++] = (char)('0' + (val % 10));
        val /= 10;
    }
    size_t out = 0;
    while (pos > 0 && out + 1 < max_len) {
        buf[out++] = tmp[--pos];
    }
    buf[out] = 0;
}

void k_hex16_to_str(uint16_t val, char* buf) {
    static const char hex[] = "0123456789ABCDEF";
    buf[0] = hex[(val >> 12) & 0xF];
    buf[1] = hex[(val >> 8) & 0xF];
    buf[2] = hex[(val >> 4) & 0xF];
    buf[3] = hex[val & 0xF];
    buf[4] = 0;
}

void k_hex8_to_str(uint8_t val, char* buf) {
    static const char hex[] = "0123456789ABCDEF";
    buf[0] = hex[(val >> 4) & 0xF];
    buf[1] = hex[val & 0xF];
    buf[2] = 0;
}
