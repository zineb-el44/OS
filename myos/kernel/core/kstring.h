#pragma once
#include "ktypes.h"

namespace KString {

    // String length
    static inline uint32_t strlen(const char* s) {
        uint32_t len = 0;
        while (s[len]) len++;
        return len;
    }

    // String compare - returns 0 if equal
    static inline int strcmp(const char* a, const char* b) {
        while (*a && (*a == *b)) { a++; b++; }
        return (unsigned char)*a - (unsigned char)*b;
    }

    // String compare with max length
    static inline int strncmp(const char* a, const char* b, uint32_t n) {
        while (n && *a && (*a == *b)) { a++; b++; n--; }
        if (n == 0) return 0;
        return (unsigned char)*a - (unsigned char)*b;
    }

    // Copy string
    static inline void strcpy(char* dst, const char* src) {
        while ((*dst++ = *src++));
    }

    // Copy n chars
    static inline void strncpy(char* dst, const char* src, uint32_t n) {
        while (n-- && (*dst++ = *src++));
    }

    // Memory set
    static inline void memset(void* ptr, uint8_t val, uint32_t size) {
        uint8_t* p = (uint8_t*)ptr;
        while (size--) *p++ = val;
    }

    // Memory copy
    static inline void memcpy(void* dst, const void* src, uint32_t size) {
        uint8_t* d = (uint8_t*)dst;
        const uint8_t* s = (const uint8_t*)src;
        while (size--) *d++ = *s++;
    }

    // Append string
    static inline void strcat(char* dst, const char* src) {
        while (*dst) dst++;
        while ((*dst++ = *src++));
    }

    // Find char in string
    static inline const char* strchr(const char* s, char c) {
        while (*s) {
            if (*s == c) return s;
            s++;
        }
        return nullptr;
    }

    // Convert int to string
    static inline void itoa(int32_t n, char* buf) {
        if (n == 0) { buf[0] = '0'; buf[1] = 0; return; }
        bool neg = n < 0;
        if (neg) n = -n;
        char tmp[12];
        int len = 0;
        while (n > 0) { tmp[len++] = '0' + (n % 10); n /= 10; }
        int start = 0;
        if (neg) { buf[start++] = '-'; }
        for (int i = len - 1; i >= 0; i--) buf[start++] = tmp[i];
        buf[start] = 0;
    }

    // Convert uint to string
    static inline void uitoa(uint32_t n, char* buf) {
        if (n == 0) { buf[0] = '0'; buf[1] = 0; return; }
        char tmp[12];
        int len = 0;
        while (n > 0) { tmp[len++] = '0' + (n % 10); n /= 10; }
        for (int i = len - 1; i >= 0; i--) buf[i] = tmp[len - 1 - i];
        buf[len] = 0;
    }

    // Convert string to int
    static inline int32_t atoi(const char* s) {
        int32_t result = 0;
        bool neg = false;
        if (*s == '-') { neg = true; s++; }
        while (*s >= '0' && *s <= '9') {
            result = result * 10 + (*s - '0');
            s++;
        }
        return neg ? -result : result;
    }
}
