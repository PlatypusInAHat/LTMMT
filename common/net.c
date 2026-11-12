#include "net.h"
#include <stdio.h>
#include <string.h>

int net_startup(void) {
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w);
}

void net_cleanup(void) {
    WSACleanup();
}

int send_all(SOCKET s, const char *buf, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, buf + sent, len - sent, 0);
        if (n == SOCKET_ERROR) return -1;
        sent += n;
    }
    return sent;
}

int recv_all(SOCKET s, char *buf, int len) {
    int got = 0;
    while (got < len) {
        int n = recv(s, buf + got, len - got, 0);
        if (n == 0) return 0;
        if (n == SOCKET_ERROR) return -1;
        got += n;
    }
    return got;
}

static void put_be32(unsigned char *p, unsigned int v) {
    p[0] = (v >> 24) & 0xff;
    p[1] = (v >> 16) & 0xff;
    p[2] = (v >> 8) & 0xff;
    p[3] = v & 0xff;
}

static unsigned int get_be32(const unsigned char *p) {
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16)
         | ((unsigned int)p[2] << 8)  | (unsigned int)p[3];
}

int send_frame(SOCKET s, const char *payload, int len) {
    if (len < 0 || len > MAX_FRAME) return -1;
    unsigned char hdr[4];
    put_be32(hdr, (unsigned int)len);
    if (send_all(s, (const char *)hdr, 4) != 4) return -1;
    if (len > 0 && send_all(s, payload, len) != len) return -1;
    return 4 + len;
}

int recv_frame(SOCKET s, char *buf, int cap, int *out_len) {
    unsigned char hdr[4];
    int r = recv_all(s, (char *)hdr, 4);
    if (r <= 0) return r;
    unsigned int n = get_be32(hdr);
    if (n > (unsigned int)cap || n > MAX_FRAME) return -1;
    if (n > 0 && recv_all(s, buf, (int)n) <= 0) return -1;
    *out_len = (int)n;
    return (int)n + 4;
}
