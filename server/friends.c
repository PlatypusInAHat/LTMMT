#include "handlers.h"
#include "net.h"
#include "proto.h"
#include "session.h"
#include "storage.h"
#include "activity.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int me(SOCKET fd, proto_msg *m, char *out_user) {
    if (m->argc < 2) { send_err(fd, "args"); return -1; }
    if (session_find_by_token(m->argv[1], out_user) != 0) { send_err(fd, "auth"); return -1; }
    return 0;
}

static int update_status(const char *a, const char *b, const char *new_st, int allow_create) {
    FILE *f;
    if (fopen_s(&f, FRIENDS_FILE, "rb") != 0 || !f) {
        if (!allow_create) return -1;
        if (fopen_s(&f, FRIENDS_FILE, "ab") != 0 || !f) return -1;
        fprintf(f, "%s|%s|%s\n", a, b, new_st);
        fclose(f);
        return 0;
    }
    char tmpp[MAX_PATH];
    snprintf(tmpp, sizeof(tmpp), "%s.tmp", FRIENDS_FILE);
    FILE *g;
    if (fopen_s(&g, tmpp, "wb") != 0 || !g) { fclose(f); return -1; }
    char line[512];
    int done = 0;
    while (fgets(line, sizeof(line), f)) {
        char copy[512]; snprintf(copy, sizeof(copy), "%s", line);
        char *p = copy;
        char *s1 = strchr(p, '|'); if (!s1) { fputs(line, g); continue; }
        *s1 = '\0';
        char *q = s1 + 1;
        char *s2 = strchr(q, '|'); if (!s2) { fputs(line, g); continue; }
        *s2 = '\0';
        int match = ((strcmp(p, a) == 0 && strcmp(q, b) == 0) ||
                     (strcmp(p, b) == 0 && strcmp(q, a) == 0));
        if (match) {
            done = 1;
            if (new_st[0]) fprintf(g, "%s|%s|%s\n", p, q, new_st);
        } else {
            fputs(line, g);
        }
    }
    if (!done && allow_create && new_st[0]) {
        fprintf(g, "%s|%s|%s\n", a, b, new_st);
        done = 1;
    }
    fclose(f); fclose(g);
    remove(FRIENDS_FILE);
    rename(tmpp, FRIENDS_FILE);
    return done ? 0 : -1;
}

static int status_of(const char *a, const char *b, char *out_st, int cap, char *out_from, int fcap) {
    FILE *f;
    if (fopen_s(&f, FRIENDS_FILE, "rb") != 0 || !f) return -1;
    char line[512];
    int rc = -1;
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        char *s1 = strchr(p, '|'); if (!s1) continue; *s1 = '\0';
        char *q = s1 + 1;
        char *s2 = strchr(q, '|'); if (!s2) continue; *s2 = '\0';
        char *st = s2 + 1;
        char *e = strpbrk(st, "\r\n"); if (e) *e = '\0';
        if ((strcmp(p, a) == 0 && strcmp(q, b) == 0) ||
            (strcmp(p, b) == 0 && strcmp(q, a) == 0)) {
            snprintf(out_st, cap, "%s", st);
            if (out_from) snprintf(out_from, fcap, "%s", p);
            rc = 0;
            break;
        }
    }
    fclose(f);
    return rc;
}

int h_friend_req(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    if (m->argc < 3) return send_err(fd, "args");
    const char *to = m->argv[2];
    if (strcmp(u, to) == 0) return send_err(fd, "self");
    if (!account_exists(to)) return send_err(fd, "no_user");
    char st[32];
    if (status_of(u, to, st, sizeof(st), NULL, 0) == 0) return send_err(fd, "exists");
    if (update_status(u, to, "PENDING", 1) != 0) return send_err(fd, "io");
    activity_log(u, "FRIEND_REQ", to);
    return send_ok(fd, "sent");
}

int h_friend_accept(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    if (m->argc < 3) return send_err(fd, "args");
    const char *from = m->argv[2];
    char st[32], initiator[USER_LEN];
    if (status_of(u, from, st, sizeof(st), initiator, sizeof(initiator)) != 0) return send_err(fd, "no_req");
    if (strcmp(st, "PENDING") != 0) return send_err(fd, "state");
    if (strcmp(initiator, u) == 0) return send_err(fd, "cant_self");
    if (update_status(u, from, "ACCEPTED", 0) != 0) return send_err(fd, "io");
    activity_log(u, "FRIEND_ACCEPT", from);
    return send_ok(fd, "accepted");
}

int h_friend_reject(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    if (m->argc < 3) return send_err(fd, "args");
    const char *from = m->argv[2];
    if (update_status(u, from, "", 0) != 0) return send_err(fd, "no_req");
    activity_log(u, "FRIEND_REJECT", from);
    return send_ok(fd, "rejected");
}

int h_friend_unfriend(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    if (m->argc < 3) return send_err(fd, "args");
    const char *other = m->argv[2];
    if (update_status(u, other, "", 0) != 0) return send_err(fd, "no_rel");
    activity_log(u, "UNFRIEND", other);
    return send_ok(fd, "unfriended");
}

int h_friend_list(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    FILE *f;
    if (fopen_s(&f, FRIENDS_FILE, "rb") != 0 || !f) return send_ok(fd, "empty");
    char line[512];
    char reply[MAX_FRAME];
    int pos = snprintf(reply, sizeof(reply), "OK|friends");
    while (fgets(line, sizeof(line), f)) {
        char copy[512]; snprintf(copy, sizeof(copy), "%s", line);
        char *p = copy;
        char *s1 = strchr(p, '|'); if (!s1) continue; *s1 = '\0';
        char *q = s1 + 1;
        char *s2 = strchr(q, '|'); if (!s2) continue; *s2 = '\0';
        char *st = s2 + 1;
        char *e = strpbrk(st, "\r\n"); if (e) *e = '\0';
        const char *other = NULL, *role = NULL;
        if (strcmp(p, u) == 0) { other = q; role = "OUT"; }
        else if (strcmp(q, u) == 0) { other = p; role = "IN"; }
        else continue;
        int w = snprintf(reply + pos, sizeof(reply) - pos, "|%s;%s;%s", other, st, role);
        if (w < 0 || w >= (int)(sizeof(reply) - pos)) break;
        pos += w;
    }
    fclose(f);
    send_frame(fd, reply, pos);
    return 0;
}
