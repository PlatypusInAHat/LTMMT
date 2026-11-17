#ifndef SESSION_H
#define SESSION_H

#include <winsock2.h>

#define SESSION_MAX 128
#define TOKEN_LEN 33
#define USER_LEN 32

typedef struct {
    int   used;
    SOCKET fd;
    char  token[TOKEN_LEN];
    char  user[USER_LEN];
} session_t;

int session_init(void);
int session_create(SOCKET fd, const char *user, char *out_token);
int session_find_by_token(const char *token, char *out_user);
int session_find_by_fd(SOCKET fd, char *out_user);
SOCKET session_fd_of_user(const char *user);
int session_drop_by_fd(SOCKET fd);

#endif
