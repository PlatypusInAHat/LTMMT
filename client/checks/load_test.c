/*
 * LTMMT - simple TCP load test written in C (Windows / Winsock).
 * 20 connected clients, each sends 50 authenticated PLACE_LIST requests.
 * Run with run_load_test.ps1; the script starts an isolated test server.
 */
#define _WIN32_WINNT 0x0600
#include "net.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLIENTS 20
#define ROUNDS 50
#define PORT 15501
#define REPLY_SIZE 2048

typedef struct {
    SOCKET sock;
    char token[64];
} TestClient;

static TestClient clients[CLIENTS];

/* Gui yeu cau da dong goi va nhan mot phan hoi. */
static int ask(SOCKET sock, const char *request, char *reply, int cap) {
    int n = 0;
    reply[0] = '\0';
    int length = (int)strlen(request);
    if (send_frame(sock, request, length) != length + 4) return 0;
    if (recv_frame(sock, reply, cap - 1, &n) <= 0) return 0;
    reply[n] = '\0';
    return 1;
}

int main(void) {
    struct sockaddr_in address;
    char request[256], reply[REPLY_SIZE];
    int connected = 0, passed = 0, failed = 0;
    ULONGLONG start, elapsed;

    for (int i = 0; i < CLIENTS; i++) clients[i].sock = INVALID_SOCKET;
    if (net_startup() != 0) { puts("ERROR: WSAStartup"); return 1; }

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    /* Mo va duy tri 20 ket noi TCP dong thoi. */
    for (int i = 0; i < CLIENTS; i++) {
        clients[i].sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (clients[i].sock == INVALID_SOCKET ||
            connect(clients[i].sock, (struct sockaddr *)&address,
                    sizeof(address)) == SOCKET_ERROR) {
            printf("ERROR: connect client %d, WSA %d\n", i + 1, WSAGetLastError());
            failed = 1;
            goto finish;
        }
        DWORD timeout_ms = 10000;
        setsockopt(clients[i].sock, SOL_SOCKET, SO_RCVTIMEO,
                   (const char *)&timeout_ms, sizeof(timeout_ms));
        setsockopt(clients[i].sock, SOL_SOCKET, SO_SNDTIMEO,
                   (const char *)&timeout_ms, sizeof(timeout_ms));
        connected++;
    }

    /* Dang ky, dang nhap va tao 1 dia diem tren moi Client. */
    for (int i = 0; i < CLIENTS; i++) {
        char user[32];
        snprintf(user, sizeof(user), "loaduser%02d", i + 1);
        snprintf(request, sizeof(request), "REGISTER|%s|demo123", user);
        if (!ask(clients[i].sock, request, reply, sizeof(reply)) ||
            strcmp(reply, "OK|registered") != 0) {
            printf("ERROR: register client %d: %s\n", i + 1, reply);
            failed = 1;
            goto finish;
        }
        snprintf(request, sizeof(request), "LOGIN|%s|demo123", user);
        if (!ask(clients[i].sock, request, reply, sizeof(reply)) ||
            strncmp(reply, "OK|login|", 9) != 0 ||
            strlen(reply + 9) != 32) {
            printf("ERROR: login client %d: %s\n", i + 1, reply);
            failed = 1;
            goto finish;
        }
        strcpy(clients[i].token, reply + 9);
        snprintf(request, sizeof(request), "PLACE_ADD|%s|Place%d|HaNoi|FOOD",
                 clients[i].token, i + 1);
        if (!ask(clients[i].sock, request, reply, sizeof(reply)) ||
            strncmp(reply, "OK|place_add|", 13) != 0) {
            printf("ERROR: place add client %d: %s\n", i + 1, reply);
            failed = 1;
            goto finish;
        }
    }

    /* Gui tat ca request cua mot vong, sau do nhan ket qua. */
    start = GetTickCount64();
    for (int round = 0; round < ROUNDS; round++) {
        for (int i = 0; i < CLIENTS; i++) {
            snprintf(request, sizeof(request), "PLACE_LIST|%s", clients[i].token);
            int n = (int)strlen(request);
            if (send_frame(clients[i].sock, request, n) != n + 4) {
                printf("ERROR: send client %d in round %d\n", i + 1, round + 1);
                failed = 1;
                goto finish;
            }
        }
        for (int i = 0; i < CLIENTS; i++) {
            int n = 0;
            if (recv_frame(clients[i].sock, reply, sizeof(reply) - 1, &n) <= 0) {
                printf("ERROR: recv client %d in round %d\n", i + 1, round + 1);
                failed = 1;
                goto finish;
            }
            reply[n] = '\0';
            if (strncmp(reply, "OK|list|", 8) != 0 ||
                strstr(reply, ";OWN") == NULL) {
                printf("ERROR: bad PLACE_LIST reply: %s\n", reply);
                failed = 1;
                goto finish;
            }
            passed++;
        }
    }

finish:
    if (passed > 0) elapsed = GetTickCount64() - start;
    else elapsed = 0;
    for (int i = 0; i < CLIENTS; i++)
        if (clients[i].sock != INVALID_SOCKET) closesocket(clients[i].sock);
    net_cleanup();

    printf("Connected clients:    %d/%d\n", connected, CLIENTS);
    printf("PLACE_LIST responses: %d/%d\n", passed, CLIENTS * ROUNDS);
    printf("Elapsed (load only):  %llu ms\n", (unsigned long long)elapsed);
    if (elapsed > 0)
        printf("Throughput (local):   %.1f req/s\n", 1000.0 * passed / (double)elapsed);
    puts(failed ? "LOAD TEST FAILED" : "LOAD TEST PASSED");
    return failed ? 1 : 0;
}
