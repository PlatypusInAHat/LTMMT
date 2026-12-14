/* TCP framing tests with two real loopback sockets (Winsock). */
#define _WIN32_WINNT 0x0600
#include "net.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Create two TCP endpoints connected through 127.0.0.1. */
static int make_pair(SOCKET *sender, SOCKET *receiver) {
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) return 0;

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(0); /* Choose a free port. */
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int size = sizeof(addr);
    if (bind(listener, (struct sockaddr *)&addr, size) == SOCKET_ERROR ||
        getsockname(listener, (struct sockaddr *)&addr, &size) == SOCKET_ERROR ||
        listen(listener, 1) == SOCKET_ERROR) {
        closesocket(listener);
        return 0;
    }

    *sender = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (*sender == INVALID_SOCKET ||
        connect(*sender, (struct sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        if (*sender != INVALID_SOCKET) closesocket(*sender);
        closesocket(listener);
        return 0;
    }
    *receiver = accept(listener, NULL, NULL);
    closesocket(listener);
    if (*receiver == INVALID_SOCKET) {
        closesocket(*sender);
        return 0;
    }
    return 1;
}

int main(void) {
    SOCKET sender = INVALID_SOCKET, receiver = INVALID_SOCKET;
    char data[64];
    int length = -1;

    assert(net_startup() == 0);
    assert(make_pair(&sender, &receiver));

    /* Normal frame: a four-byte length header and five bytes of data. */
    assert(send_frame(sender, "HELLO", 5) == 9);
    assert(recv_frame(receiver, data, sizeof(data), &length) == 9);
    assert(length == 5);
    assert(memcmp(data, "HELLO", 5) == 0);

    /* Two successive frames must remain separate. */
    assert(send_frame(sender, "ONE", 3) == 7);
    assert(send_frame(sender, "TWO", 3) == 7);
    assert(recv_frame(receiver, data, sizeof(data), &length) == 7);
    assert(length == 3 && memcmp(data, "ONE", 3) == 0);
    assert(recv_frame(receiver, data, sizeof(data), &length) == 7);
    assert(length == 3 && memcmp(data, "TWO", 3) == 0);

    /* A zero-length payload is allowed. */
    assert(send_frame(sender, "", 0) == 4);
    assert(recv_frame(receiver, data, sizeof(data), &length) == 4);
    assert(length == 0);

    /* The sender rejects invalid frame lengths before transmission. */
    assert(send_frame(sender, "X", -1) == -1);
    assert(send_frame(sender, "X", MAX_FRAME + 1) == -1);

    closesocket(sender);
    assert(recv_frame(receiver, data, sizeof(data), &length) == 0);
    closesocket(receiver);

    /* Reject a frame whose payload exceeds the receiver buffer. */
    assert(make_pair(&sender, &receiver));
    assert(send_frame(sender, "ABCDE", 5) == 9);
    assert(recv_frame(receiver, data, 4, &length) == -1);
    closesocket(sender);
    closesocket(receiver);

    /* Reject a declared frame size larger than MAX_FRAME. */
    assert(make_pair(&sender, &receiver));
    const unsigned char too_big[4] = {0, 1, 0, 1}; /* 65537 bytes. */
    assert(send_all(sender, (const char *)too_big, 4) == 4);
    assert(recv_frame(receiver, data, sizeof(data), &length) == -1);
    closesocket(sender);
    closesocket(receiver);

    /* A broken connection must not be accepted as a complete frame. */
    assert(make_pair(&sender, &receiver));
    const unsigned char header[4] = {0, 0, 0, 5};
    assert(send_all(sender, (const char *)header, 4) == 4);
    assert(send_all(sender, "ABC", 3) == 3);
    assert(shutdown(sender, SD_SEND) == 0);
    assert(recv_frame(receiver, data, sizeof(data), &length) == -1);
    closesocket(sender);
    closesocket(receiver);

    /* Invalid sockets should cause networking functions to fail cleanly. */
    assert(send_all(INVALID_SOCKET, "X", 1) == -1);
    assert(recv_all(INVALID_SOCKET, data, 1) == -1);
    assert(send_frame(INVALID_SOCKET, "X", 1) == -1);
    assert(recv_frame(INVALID_SOCKET, data, sizeof(data), &length) == -1);

    net_cleanup();
    puts("PASS: test_net");
    return 0;
}
