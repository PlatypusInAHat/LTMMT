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

static int need_login(SOCKET fd, proto_msg *m, char *out_user) {
    if (m->argc < 2) { send_err(fd, "args"); return -1; }
    if (session_find_by_token(m->argv[1], out_user) != 0) { send_err(fd, "auth"); return -1; }
    return 0;
}

static const char *const categories[] = { "FOOD", "CAFE", "CINEMA", "FASHION" };

int h_category_list(SOCKET fd, proto_msg *m) {
    char user[USER_LEN];
    if (need_login(fd, m, user) != 0) return 0;
    if (m->argc != 2) return send_err(fd, "args");
    char reply[256] = "OK|categories|";
    size_t pos = strlen(reply);
    for (size_t i = 0; i < sizeof(categories)/sizeof(categories[0]); ++i) {
        int n = snprintf(reply + pos, sizeof(reply) - pos, "%s%s", i ? ";" : "", categories[i]);
        if (n < 0 || (size_t)n >= sizeof(reply) - pos) return send_err(fd, "size");
        pos += n;
    }
    return send_frame(fd, reply, (int)pos);
}

static const char *place_error(const char *name, const char *addr, const char *category) {
    if (!*name || !*addr || strlen(name) > 255 || strlen(addr) > 255 ||
        strchr(name, ';') || strchr(addr, ';')) return "args";
    for (size_t i = 0; i < sizeof(categories)/sizeof(categories[0]); ++i)
        if (strcmp(categories[i], category) == 0) return NULL;
    return "bad_category";
}

int h_place_add(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (need_login(fd, m, u) != 0) return 0;
    if (m->argc != 5) return send_err(fd, "args");
    const char *name = m->argv[2];
    const char *addr = m->argv[3];
    const char *category = m->argv[4];
    const char *error = place_error(name, addr, category);
    if (error) return send_err(fd, error);
    int id = places_next_id();
    FILE *f;
    if (fopen_s(&f, PLACES_FILE, "ab") != 0 || !f) return send_err(fd, "io");
    fprintf(f, "%d|%s|%s|%s|%s\n", id, u, name, addr, category);
    fclose(f);
    char idbuf[16]; snprintf(idbuf, sizeof(idbuf), "%d", id);
    activity_log(u, "PLACE_ADD", idbuf);
    const char *a[] = { "OK", "place_add", idbuf };
    char out[256];
    int n = proto_format(out, sizeof(out), 3, a);
    if (n > 0) send_frame(fd, out, n);
    return 0;
}

int h_place_list(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (need_login(fd, m, u) != 0) return 0;
    FILE *f;
    if (fopen_s(&f, PLACES_FILE, "rb") != 0 || !f) return send_ok(fd, "empty");
    char line[2048];
    char reply[MAX_FRAME];
    int pos = snprintf(reply, sizeof(reply), "OK|list");
    while (fgets(line, sizeof(line), f)) {
        char buf[2048]; snprintf(buf, sizeof(buf), "%s", line);
        char *p = buf;
        int id = atoi(p);
        char *s1 = strchr(p, '|'); if (!s1) continue;
        char *owner = s1 + 1;
        char *s2 = strchr(owner, '|'); if (!s2) continue;
        *s2 = '\0';
        char *name = s2 + 1;
        char *s3 = strchr(name, '|'); if (!s3) continue;
        *s3 = '\0';
        char *addr = s3 + 1;
        char *e = strpbrk(addr, "\r\n"); if (e) *e = '\0';
        char *sep = strchr(addr, '|');
        const char *category = "";
        if (sep) { *sep = 0; category = sep + 1; }
        const char *flag;
        if (strcmp(owner, u) == 0) flag = "OWN";
        else if (friends_are_accepted(u, owner)) flag = "SHARED";
        else continue;
        int w = snprintf(reply + pos, sizeof(reply) - pos, "|%d;%s;%s;%s;%s;%s",
                         id, owner, name, addr, category, flag);
        if (w < 0 || w >= (int)(sizeof(reply) - pos)) break;
        pos += w;
    }
    fclose(f);
    send_frame(fd, reply, pos);
    return 0;
}

int h_place_edit(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (need_login(fd, m, u) != 0) return 0;
    if (m->argc != 6) return send_err(fd, "args");
    int tid = atoi(m->argv[2]);
    const char *new_name = m->argv[3];
    const char *new_addr = m->argv[4];

    const char *category = m->argv[5];
    const char *error = place_error(new_name, new_addr, category);
    if (error) return send_err(fd, error);
    FILE *f;
    if (fopen_s(&f, PLACES_FILE, "rb") != 0 || !f) return send_err(fd, "io");
    char tmpp[MAX_PATH];
    snprintf(tmpp, sizeof(tmpp), "%s.tmp", PLACES_FILE);
    FILE *g;
    if (fopen_s(&g, tmpp, "wb") != 0 || !g) { fclose(f); return send_err(fd, "io"); }
    char line[2048];
    int found = 0, owned = 0;
    while (fgets(line, sizeof(line), f)) {
        char copy[2048]; snprintf(copy, sizeof(copy), "%s", line);
        char *p = copy;
        int id = atoi(p);
        char *s1 = strchr(p, '|'); if (!s1) { fputs(line, g); continue; }
        char *owner = s1 + 1;
        char *s2 = strchr(owner, '|'); if (!s2) { fputs(line, g); continue; }
        *s2 = '\0';
        if (id == tid) {
            found = 1;
            if (strcmp(owner, u) != 0) { fputs(line, g); continue; }
            owned = 1;
            fprintf(g, "%d|%s|%s|%s|%s\n", id, u, new_name, new_addr, category);
        } else {
            fputs(line, g);
        }
    }
    int failed = ferror(f) || ferror(g);
    fclose(f);
    if (fclose(g) != 0) failed = 1;
    if (failed || !MoveFileExA(tmpp, PLACES_FILE, MOVEFILE_REPLACE_EXISTING)) {
        remove(tmpp);
        return send_err(fd, "io");
    }
    if (!found) return send_err(fd, "no_id");
    if (!owned) return send_err(fd, "not_owner");
    char idbuf[16]; snprintf(idbuf, sizeof(idbuf), "%d", tid);
    activity_log(u, "PLACE_EDIT", idbuf);
    return send_ok(fd, "edited");
}

int h_place_del(SOCKET fd, proto_msg *m) {
    char u[USER_LEN];
    if (need_login(fd, m, u) != 0) return 0;
    if (m->argc < 3) return send_err(fd, "args");
    int tid = atoi(m->argv[2]);

    FILE *f;
    if (fopen_s(&f, PLACES_FILE, "rb") != 0 || !f) return send_err(fd, "io");
    char tmpp[MAX_PATH];
    snprintf(tmpp, sizeof(tmpp), "%s.tmp", PLACES_FILE);
    FILE *g;
    if (fopen_s(&g, tmpp, "wb") != 0 || !g) { fclose(f); return send_err(fd, "io"); }
    char line[2048];
    int found = 0, owned = 0;
    while (fgets(line, sizeof(line), f)) {
        char copy[2048]; snprintf(copy, sizeof(copy), "%s", line);
        char *p = copy;
        int id = atoi(p);
        char *s1 = strchr(p, '|');
        int keep = 1;
        if (s1) {
            char *owner = s1 + 1;
            char *s2 = strchr(owner, '|'); if (s2) *s2 = '\0';
            if (id == tid) {
                found = 1;
                if (strcmp(owner, u) == 0) { owned = 1; keep = 0; }
            }
        }
        if (keep) fputs(line, g);
    }
    int failed = ferror(f) || ferror(g);
    fclose(f);
    if (fclose(g) != 0) failed = 1;
    if (failed || !MoveFileExA(tmpp, PLACES_FILE, MOVEFILE_REPLACE_EXISTING)) {
        remove(tmpp);
        return send_err(fd, "io");
    }
    if (!found) return send_err(fd, "no_id");
    if (!owned) return send_err(fd, "not_owner");
    char idbuf[16]; snprintf(idbuf, sizeof(idbuf), "%d", tid);
    activity_log(u, "PLACE_DEL", idbuf);
    return send_ok(fd, "deleted");
}
