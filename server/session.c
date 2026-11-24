#include "session.h"
#include "util.h"
#include <stdio.h>
#include <string.h>

static session_t g_sess[SESSION_MAX];

int session_init(void) {
    for (int i = 0; i < SESSION_MAX; i++) g_sess[i].used = 0;
    return 0;
}

int session_create(SOCKET fd, const char *user, char *out_token) {
    for (int i = 0; i < SESSION_MAX; i++) {
        if (g_sess[i].used && g_sess[i].fd == fd) g_sess[i].used = 0;
    }
    for (int i = 0; i < SESSION_MAX; i++) {
        if (!g_sess[i].used) {
            g_sess[i].used = 1;
            g_sess[i].fd = fd;
            if (util_new_token(g_sess[i].token, TOKEN_LEN) != 0) { g_sess[i].used = 0; return -1; }
            snprintf(g_sess[i].user, USER_LEN, "%s", user);
            snprintf(out_token, TOKEN_LEN, "%s", g_sess[i].token);
            return 0;
        }
    }
    return -1;
}

int session_find_by_token(const char *token, char *out_user) {
    for (int i = 0; i < SESSION_MAX; i++) {
        if (g_sess[i].used && strcmp(g_sess[i].token, token) == 0) {
            if (out_user) snprintf(out_user, USER_LEN, "%s", g_sess[i].user);
            return 0;
        }
    }
    return -1;
}

int session_find_by_fd(SOCKET fd, char *out_user) {
    for (int i = 0; i < SESSION_MAX; i++) {
        if (g_sess[i].used && g_sess[i].fd == fd) {
            if (out_user) snprintf(out_user, USER_LEN, "%s", g_sess[i].user);
            return 0;
        }
    }
    return -1;
}

SOCKET session_fd_of_user(const char *user) {
    for (int i = 0; i < SESSION_MAX; i++) {
        if (g_sess[i].used && strcmp(g_sess[i].user, user) == 0) return g_sess[i].fd;
    }
    return INVALID_SOCKET;
}

int session_drop_by_fd(SOCKET fd) {
    for (int i = 0; i < SESSION_MAX; i++) {
        if (g_sess[i].used && g_sess[i].fd == fd) g_sess[i].used = 0;
    }
    return 0;
}
