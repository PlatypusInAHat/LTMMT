#include "net.h"
#include "proto.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define BUF_CAP (MAX_FRAME + 1)

static SOCKET connect_to(const char *host, int port) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return INVALID_SOCKET;
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons((u_short)port);
    sa.sin_addr.s_addr = inet_addr(host);
    if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) == SOCKET_ERROR) {
        closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

static void chomp(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r')) s[--n] = '\0';
}

int main(int argc, char **argv) {
    SetConsoleOutputCP(65001);
    const char *host = (argc > 1) ? argv[1] : "127.0.0.1";
    int port = (argc > 2) ? atoi(argv[2]) : 5500;

    if (net_startup() != 0) { fprintf(stderr, "WSAStartup failed\n"); return 1; }

    SOCKET s = connect_to(host, port);
    if (s == INVALID_SOCKET) {
        fprintf(stderr, "Khong ket noi duoc %s:%d\n", host, port);
        return 1;
    }
    printf("Da ket noi %s:%d\n", host, port);

    for (;;) {
        printf("\n> ");
        char line[1024];
        if (!fgets(line, sizeof(line), stdin)) break;
        chomp(line);
        if (line[0] == '\0') continue;
        if (strcmp(line, "quit") == 0 || strcmp(line, "exit") == 0) break;

        int len = (int)strlen(line);
        if (send_frame(s, line, len) < 0) {
            fprintf(stderr, "send err\n"); break;
        }

        char buf[BUF_CAP];
        int rl = 0;
        int r = recv_frame(s, buf, BUF_CAP - 1, &rl);
        if (r <= 0) { fprintf(stderr, "server disconnected\n"); break; }
        buf[rl] = '\0';
        printf("< %s\n", buf);
    }

    closesocket(s);
    net_cleanup();
    return 0;
}
