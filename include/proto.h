#ifndef PROTO_H
#define PROTO_H

#include <stddef.h>

#define PROTO_MAX_ARGS 16
#define PROTO_SEP '|'

typedef struct {
    int    argc;
    char  *argv[PROTO_MAX_ARGS];
} proto_msg;

int proto_parse(char *buf, int len, proto_msg *m);
int proto_format(char *out, int cap, int argc, const char *const *argv);

#endif
