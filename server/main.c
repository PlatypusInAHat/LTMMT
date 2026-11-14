#include "net.h"
#include "proto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CLIENTS 64
#define BUF_CAP (MAX_FRAME + 1)

typedef struct {
    SOCKET fd;
    char   ip[64];
} client_t;

static client_t g_clients[MAX_CLIENTS];

static int add_client(SOCKET fd, const char *ip) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (g_clients[i].fd == INVALID_SOCKET) {
            g_clients[i].fd = fd;
            snprintf(g_clients[i].ip, sizeof(g_clients[i].ip), "%s", ip);
            return i;
        }
    }
    return -1;
}

static void drop_client(int idx) {
    if (g_clients[idx].fd != INVALID_SOCKET) {
        closesocket(g_clients[idx].fd);
        g_clients[idx].fd = INVALID_SOCKET;
        g_clients[idx].ip[0] = '\0';
    }
}

static void echo_handle(int idx, char *buf, int len) {
    proto_msg m;
    if (proto_parse(buf, len, &m) < 1) {
        const char *err[] = {"ERR", "bad_msg"};
        char out[128]; int n = proto_format(out, sizeof(out), 2, err);
        send_frame(g_clients[idx].fd, out, n);
        return;
    }
    printf("[%s] cmd=%s argc=%d\n", g_clients[idx].ip, m.argv[0], m.argc);
    const char *a[] = {"OK", m.argv[0]};
    char out[BUF_CAP];
    int n = proto_format(out, sizeof(out), 2, a);
    if (n > 0) send_frame(g_clients[idx].fd, out, n);
}

int main(int argc, char **argv) {
    int port = (argc > 1) ? atoi(argv[1]) : 5500;

    if (net_startup() != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }

    for (int i = 0; i < MAX_CLIENTS; i++) g_clients[i].fd = INVALID_SOCKET;

    SOCKET listen_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_fd == INVALID_SOCKET) { fprintf(stderr, "socket err\n"); return 1; }

    int yes = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_ANY);
    sa.sin_port = htons((u_short)port);

    if (bind(listen_fd, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
        fprintf(stderr, "bind err %d\n", WSAGetLastError()); return 1;
    }
    if (listen(listen_fd, 16) == SOCKET_ERROR) {
        fprintf(stderr, "listen err\n"); return 1;
    }

    printf("Server listening on :%d\n", port);

    for (;;) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(listen_fd, &rfds);
        for (int i = 0; i < MAX_CLIENTS; i++)
            if (g_clients[i].fd != INVALID_SOCKET) FD_SET(g_clients[i].fd, &rfds);

        int ready = select(0, &rfds, NULL, NULL, NULL);
        if (ready == SOCKET_ERROR) { fprintf(stderr, "select err\n"); break; }

        if (FD_ISSET(listen_fd, &rfds)) {
            struct sockaddr_in ca;
            int cal = sizeof(ca);
            SOCKET nfd = accept(listen_fd, (struct sockaddr *)&ca, &cal);
            if (nfd != INVALID_SOCKET) {
                char ip[64];
                snprintf(ip, sizeof(ip), "%s:%d",
                         inet_ntoa(ca.sin_addr), ntohs(ca.sin_port));
                int idx = add_client(nfd, ip);
                if (idx < 0) closesocket(nfd);
                else printf("+ client %s (slot %d)\n", ip, idx);
            }
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            SOCKET fd = g_clients[i].fd;
            if (fd == INVALID_SOCKET || !FD_ISSET(fd, &rfds)) continue;

            char buf[BUF_CAP];
            int len = 0;
            int r = recv_frame(fd, buf, BUF_CAP - 1, &len);
            if (r <= 0) {
                printf("- client %s closed\n", g_clients[i].ip);
                drop_client(i);
                continue;
            }
            buf[len] = '\0';
            echo_handle(i, buf, len);
        }
    }

    closesocket(listen_fd);
    net_cleanup();
    return 0;
}
