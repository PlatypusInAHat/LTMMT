#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

int util_hash_pw(const char *pw, char *out_hex, int cap);
int util_new_token(char *out_hex, int cap);
int util_random(unsigned char *buf, int len);
int util_now_iso(char *out, int cap);

#endif
