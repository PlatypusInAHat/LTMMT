#include "handlers.h"
#include "net.h"
#include "proto.h"
#include "activity.h"
#include "session.h"
#include <string.h>
#include <stdio.h>

int send_ok(SOCKET fd, const char *arg) {
    const char *a[] = { "OK", arg ? arg : "" };
    char out[256];
    int n = proto_format(out, sizeof(out), 2, a);
    if (n > 0) send_frame(fd, out, n);
    return 0;
}

/* The select loop dispatches one request at a time. Only route-table names
   enter the log; arguments can contain passwords and session tokens. */
static const char *active_command = "REQUEST";

int send_err(SOCKET fd, const char *reason) {
    char user[USER_LEN];
    char detail[80];
    snprintf(detail, sizeof(detail), "ERR:%s", reason ? reason : "err");
    activity_log(session_find_by_fd(fd, user) == 0 ? user : "-", active_command, detail);
    const char *a[] = { "ERR", reason ? reason : "err" };
    char out[256];
    int n = proto_format(out, sizeof(out), 2, a);
    if (n > 0) send_frame(fd, out, n);
    return 0;
}

typedef struct {
    const char *cmd;
    handler_fn  fn;
} route_t;

static const route_t ROUTES[] = {
    { "REGISTER",       h_register },
    { "LOGIN",          h_login },
    { "LOGOUT",         h_logout },
    { "CATEGORY_LIST",  h_category_list },
    { "PLACE_ADD",      h_place_add },
    { "PLACE_LIST",     h_place_list },
    { "PLACE_EDIT",     h_place_edit },
    { "PLACE_DEL",      h_place_del },
    { "FRIEND_REQ",     h_friend_req },
    { "FRIEND_ACCEPT",  h_friend_accept },
    { "FRIEND_REJECT",  h_friend_reject },
    { "UNFRIEND",       h_friend_unfriend },
    { "FRIEND_LIST",    h_friend_list },
    { "PLACE_TAG",      h_place_tag },
    { "TAG_LIST",       h_tag_list },
};

int dispatch(SOCKET fd, proto_msg *m) {
    if (m->argc < 1) return send_err(fd, "empty");
    const char *cmd = m->argv[0];
    for (size_t i = 0; i < sizeof(ROUTES)/sizeof(ROUTES[0]); i++) {
        if (strcmp(ROUTES[i].cmd, cmd) != 0) continue;
        active_command = ROUTES[i].cmd;
        int result = ROUTES[i].fn(fd, m);
        active_command = "REQUEST";
        return result;
    }
    return send_err(fd, "unknown_cmd");
}
