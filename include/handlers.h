#ifndef HANDLERS_H
#define HANDLERS_H

#include <winsock2.h>
#include "proto.h"

typedef int (*handler_fn)(SOCKET fd, proto_msg *m);

int dispatch(SOCKET fd, proto_msg *m);

int account_exists(const char *name);
int h_register(SOCKET fd, proto_msg *m);
int h_login(SOCKET fd, proto_msg *m);
int h_logout(SOCKET fd, proto_msg *m);

int h_category_list(SOCKET fd, proto_msg *m);
int h_place_add(SOCKET fd, proto_msg *m);
int h_place_list(SOCKET fd, proto_msg *m);
int h_place_edit(SOCKET fd, proto_msg *m);
int h_place_del(SOCKET fd, proto_msg *m);

int h_friend_req(SOCKET fd, proto_msg *m);
int h_friend_accept(SOCKET fd, proto_msg *m);
int h_friend_reject(SOCKET fd, proto_msg *m);
int h_friend_unfriend(SOCKET fd, proto_msg *m);
int h_friend_list(SOCKET fd, proto_msg *m);

int h_place_tag(SOCKET fd, proto_msg *m);
int h_tag_list(SOCKET fd, proto_msg *m);

int send_err(SOCKET fd, const char *reason);
int send_ok(SOCKET fd, const char *arg);

#endif
