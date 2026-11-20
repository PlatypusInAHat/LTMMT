#include "store_api.h"
#include "storage.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int place_get(int id, char *out_owner, int ocap, char *out_name, int ncap, char *out_addr, int acap) {
    FILE *f;
    if (fopen_s(&f, PLACES_FILE, "rb") != 0 || !f) return -1;
    char line[2048];
    int rc = -1;
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        int lid = atoi(p);
        if (lid != id) continue;
        char *s1 = strchr(p, '|'); if (!s1) break;
        char *owner = s1 + 1;
        char *s2 = strchr(owner, '|'); if (!s2) break;
        *s2 = '\0';
        char *name = s2 + 1;
        char *s3 = strchr(name, '|'); if (!s3) break;
        *s3 = '\0';
        char *addr = s3 + 1;
        char *s4 = strchr(addr, '|'); if (s4) *s4 = '\0';
        else { s4 = strpbrk(addr, "\r\n"); if (s4) *s4 = '\0'; }
        snprintf(out_owner, ocap, "%s", owner);
        snprintf(out_name, ncap, "%s", name);
        snprintf(out_addr, acap, "%s", addr);
        rc = 0;
        break;
    }
    fclose(f);
    return rc;
}

int friends_are_accepted(const char *a, const char *b) {
    FILE *f;
    if (fopen_s(&f, FRIENDS_FILE, "rb") != 0 || !f) return 0;
    char line[512];
    int ok = 0;
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        char *s1 = strchr(p, '|'); if (!s1) continue;
        *s1 = '\0';
        char *q = s1 + 1;
        char *s2 = strchr(q, '|'); if (!s2) continue;
        *s2 = '\0';
        char *st = s2 + 1;
        char *e = strpbrk(st, "\r\n"); if (e) *e = '\0';
        if (strcmp(st, "ACCEPTED") != 0) continue;
        if ((strcmp(p, a) == 0 && strcmp(q, b) == 0) ||
            (strcmp(p, b) == 0 && strcmp(q, a) == 0)) { ok = 1; break; }
    }
    fclose(f);
    return ok;
}
