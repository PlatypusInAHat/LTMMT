#include "util.h"
#include <windows.h>
#include <bcrypt.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

int util_random(unsigned char *buf, int len) {
    NTSTATUS st = BCryptGenRandom(NULL, buf, len, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return st == 0 ? 0 : -1;
}

static void hex_of(const unsigned char *in, int n, char *out) {
    static const char hx[] = "0123456789abcdef";
    for (int i = 0; i < n; i++) {
        out[i*2]   = hx[(in[i] >> 4) & 0xf];
        out[i*2+1] = hx[in[i] & 0xf];
    }
    out[n*2] = '\0';
}

int util_hash_pw(const char *pw, char *out_hex, int cap) {
    if (cap < 65) return -1;
    BCRYPT_ALG_HANDLE alg;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0) return -1;
    unsigned char dig[32];
    ULONG dlen = 32;
    NTSTATUS st = BCryptHash(alg, NULL, 0, (PUCHAR)pw, (ULONG)strlen(pw), dig, dlen);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (st != 0) return -1;
    hex_of(dig, 32, out_hex);
    return 0;
}

int util_new_token(char *out_hex, int cap) {
    if (cap < 33) return -1;
    unsigned char r[16];
    if (util_random(r, 16) != 0) return -1;
    hex_of(r, 16, out_hex);
    return 0;
}

int util_now_iso(char *out, int cap) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_s(&tm, &t);
    return (int)strftime(out, cap, "%Y-%m-%dT%H:%M:%S", &tm);
}
