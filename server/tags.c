#include "handlers.h"
#include "net.h"
#include "proto.h"
#include "session.h"
#include "storage.h"
#include "store_api.h"
#include "activity.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int me(SOCKET fd, proto_msg *m, char *out_user) {
    if (m->argc < 2) { send_err(fd, "args"); return -1; }
    if (session_find_by_token(m->argv[1], out_user) != 0) { send_err(fd, "auth"); return -1; }
    return 0;
}

int h_place_tag(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    if (m->argc < 4) return send_err(fd, "args");
    int pid = atoi(m->argv[2]);
    const char *target = m->argv[3];
    char owner[USER_LEN], name[256], addr[256];
    if (place_get(pid, owner, sizeof(owner), name, sizeof(name), addr, sizeof(addr)) != 0)
        return send_err(fd, "no_place");
    if (strcmp(owner, u) != 0) return send_err(fd, "not_owner");
    if (strcmp(target, u) == 0) return send_err(fd, "self");
    if (!friends_are_accepted(u, target)) return send_err(fd, "not_friend");

    SOCKET tfd = session_fd_of_user(target);
    int delivered = 0;
    if (tfd != INVALID_SOCKET) {
        char pidbuf[16]; snprintf(pidbuf, sizeof(pidbuf), "%d", pid);
        const char *na[] = { "NOTIFY", "TAG", pidbuf, u };
        char nout[512];
        int nn = proto_format(nout, sizeof(nout), 4, na);
        if (nn > 0 && send_frame(tfd, nout, nn) > 0) delivered = 1;
    }
    FILE *tf;
    if (fopen_s(&tf, TAGS_FILE, "ab") != 0 || !tf) return send_err(fd, "io");
    fprintf(tf, "%d|%s|%s|%d\n", pid, u, target, delivered);
    fclose(tf);

    char detail[128]; snprintf(detail, sizeof(detail), "%d->%s", pid, target);
    activity_log(u, "PLACE_TAG", detail);
    return send_ok(fd, "tagged");
}

int h_tag_list(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (me(fd, m, u) != 0) return 0;
    FILE *f;
    if (fopen_s(&f, TAGS_FILE, "rb") != 0 || !f) return send_ok(fd, "empty");
    char line[4096];
    char reply[MAX_FRAME];
    int pos = snprintf(reply, sizeof(reply), "OK|tags");
    while (fgets(line, sizeof(line), f)) {
        char copy[4096]; snprintf(copy, sizeof(copy), "%s", line);
        char *p = copy;
        int pid = atoi(p);
        char *s1 = strchr(p, '|'); if (!s1) continue;
        char *tagger = s1 + 1;
        char *s2 = strchr(tagger, '|'); if (!s2) continue; *s2 = '\0';
        char *tagged = s2 + 1;
        char *s3 = strchr(tagged, '|'); if (!s3) continue; *s3 = '\0';
        if (strcmp(tagged, u) != 0) continue;
        char owner[USER_LEN], name[256], addr[256];
        if (place_get(pid, owner, sizeof(owner), name, sizeof(name), addr, sizeof(addr)) != 0) continue;
        int w = snprintf(reply + pos, sizeof(reply) - pos, "|%d;%s;%s;%s", pid, tagger, name, addr);
        if (w < 0 || w >= (int)(sizeof(reply) - pos)) break;
        pos += w;
    }
    fclose(f);
    send_frame(fd, reply, pos);
    return 0;
}
