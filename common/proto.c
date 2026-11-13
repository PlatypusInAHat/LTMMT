#include "proto.h"
#include <string.h>
#include <stdio.h>

int proto_parse(char *buf, int len, proto_msg *m) {
    m->argc = 0;
    if (len <= 0) return -1;
    m->argv[m->argc++] = buf;
    for (int i = 0; i < len; i++) {
        if (buf[i] == PROTO_SEP) {
            buf[i] = '\0';
            if (m->argc >= PROTO_MAX_ARGS) return -1;
            m->argv[m->argc++] = &buf[i + 1];
        } else if (buf[i] == '\n' || buf[i] == '\r') {
            buf[i] = '\0';
        }
    }
    return m->argc;
}

int proto_format(char *out, int cap, int argc, const char *const *argv) {
    int pos = 0;
    for (int i = 0; i < argc; i++) {
        int n = snprintf(out + pos, cap - pos, "%s%s",
                         argv[i], (i + 1 < argc) ? "|" : "");
        if (n < 0 || n >= cap - pos) return -1;
        pos += n;
    }
    return pos;
}
