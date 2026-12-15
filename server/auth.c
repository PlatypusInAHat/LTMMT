#include "handlers.h"
#include "net.h"
#include "proto.h"
#include "session.h"
#include "storage.h"
#include "util.h"
#include "activity.h"
#include <stdio.h>
#include <string.h>

static int user_find(const char *name, char *out_hash, int cap) {
    FILE *f;
    if (fopen_s(&f, USERS_FILE, "rb") != 0 || !f) return -1;
    char line[512];
    int rc = -1;
    while (fgets(line, sizeof(line), f)) {
        char *s = strchr(line, '|');
        if (!s) continue;
        *s = '\0';
        if (strcmp(line, name) == 0) {
            char *h = s + 1;
            char *e = strpbrk(h, "\r\n");
            if (e) *e = '\0';
            if (out_hash) snprintf(out_hash, cap, "%s", h);
            rc = 0;
            break;
        }
    }
    fclose(f);
    return rc;
}

int account_exists(const char *name) {
    return user_find(name, NULL, 0) == 0;
}

int h_register(SOCKET fd, proto_msg *m) {
    if (m->argc < 3) return send_err(fd, "args");
    const char *u = m->argv[1];
    const char *p = m->argv[2];
    if (!*u || !*p) return send_err(fd, "empty");
    if (strchr(u, '|') || strlen(u) >= USER_LEN) return send_err(fd, "bad_user");
    if (user_find(u, NULL, 0) == 0) return send_err(fd, "exists");
    char hash[65];
    if (util_hash_pw(p, hash, sizeof(hash)) != 0) return send_err(fd, "hash");
    FILE *f;
    if (fopen_s(&f, USERS_FILE, "ab") != 0 || !f) return send_err(fd, "io");
    fprintf(f, "%s|%s\n", u, hash);
    fclose(f);
    activity_log(u, "REGISTER", "");
    return send_ok(fd, "registered");
}

int h_login(SOCKET fd, proto_msg *m) {
    if (m->argc < 3) return send_err(fd, "args");
    const char *u = m->argv[1];
    const char *p = m->argv[2];
    char have[65];
    if (user_find(u, have, sizeof(have)) != 0) return send_err(fd, "no_user");
    char hash[65];
    if (util_hash_pw(p, hash, sizeof(hash)) != 0) return send_err(fd, "hash");
    if (strcmp(hash, have) != 0) return send_err(fd, "bad_pw");
    char tok[TOKEN_LEN];
    if (session_create(fd, u, tok) != 0) return send_err(fd, "sess");
    activity_log(u, "LOGIN", "");
    const char *a[] = { "OK", "login", tok };
    char out[256];
    int n = proto_format(out, sizeof(out), 3, a);
    if (n > 0) send_frame(fd, out, n);

    FILE *tf;
    if (fopen_s(&tf, TAGS_FILE, "r+b") == 0 && tf) {
        char line[4096];
        while (fgets(line, sizeof(line), tf)) {
            char buf[4096]; snprintf(buf, sizeof(buf), "%s", line);
            char *pid = buf;
            char *s1 = strchr(pid, '|'); if (!s1) continue; *s1 = '\0';
            char *tagger = s1 + 1;
            char *s2 = strchr(tagger, '|'); if (!s2) continue; *s2 = '\0';
            char *tagged = s2 + 1;
            char *s3 = strchr(tagged, '|'); if (!s3) continue; *s3 = '\0';
            char *delv = s3 + 1;
            char *e = strpbrk(delv, "\r\n"); if (e) *e = '\0';
            if (strcmp(tagged, u) != 0) continue;
            if (strcmp(delv, "0") != 0) continue;
            const char *na[] = { "NOTIFY", "TAG", pid, tagger };
            char nout[512];
            int nn = proto_format(nout, sizeof(nout), 4, na);
            if (nn <= 0 || send_frame(fd, nout, nn) <= 0) break;

            /* Binary mode keeps file offsets equal to byte offsets in line. */
            long next = ftell(tf);
            long flag_offset = next - (long)strlen(line) + (long)(delv - buf);
            if (next < 0 || fseek(tf, flag_offset, SEEK_SET) != 0 ||
                fputc('1', tf) == EOF || fseek(tf, next, SEEK_SET) != 0) {
                activity_log(u, "NOTIFY", "delivery flag write failed");
                break;
            }
        }
        fclose(tf);
    }
    return 0;
}

int h_logout(SOCKET fd, proto_msg *m) {
    (void)m;
    char u[USER_LEN];
    if (session_find_by_fd(fd, u) == 0) activity_log(u, "LOGOUT", "");
    session_drop_by_fd(fd);
    return send_ok(fd, "bye");
}
