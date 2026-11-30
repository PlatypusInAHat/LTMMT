#ifndef VALIDATE_H
#define VALIDATE_H

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int valid_text(const char *s, int max) {
    if (!s || !*s || strlen(s) > (size_t)max) return 0;
    for (int i = 0; s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '|' || c == ';' || c < 32 || c == 127) return 0;
    }
    return 1;
}

static int valid_user(const char *s) {
    if (!s || !*s || strlen(s) > 31) return 0;
    for (int i = 0; s[i]; i++) {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.')) return 0;
    }
    return 1;
}

static int valid_password(const char *s) {
    if (!s || !*s || strlen(s) > 120) return 0;
    for (int i = 0; s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '|' || c < 32 || c == 127) return 0;
    }
    return 1;
}

static int valid_id(const char *s) {
    if (!s || !*s) return 0;
    for (int i = 0; s[i]; i++) {
        if (s[i] < '0' || s[i] > '9') return 0;
    }
    errno = 0;
    long id = strtol(s, NULL, 10);
    return errno == 0 && id > 0 && id <= INT_MAX;
}

#endif
