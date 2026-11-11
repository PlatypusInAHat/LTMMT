#ifndef NET_H
#define NET_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <stddef.h>

#define MAX_FRAME (64 * 1024)

int net_startup(void);
void net_cleanup(void);

int send_all(SOCKET s, const char *buf, int len);
int recv_all(SOCKET s, char *buf, int len);

int send_frame(SOCKET s, const char *payload, int len);
int recv_frame(SOCKET s, char *buf, int cap, int *out_len);

#endif
