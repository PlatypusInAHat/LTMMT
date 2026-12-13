#include "proto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    char buf[256];
    const char *args[] = {"REGISTER", "quang", "123456"};
    int n = proto_format(buf, sizeof(buf), 3, args);
    assert(n == (int)strlen("REGISTER|quang|123456"));
    buf[n] = '\0';
    assert(strcmp(buf, "REGISTER|quang|123456") == 0);

    proto_msg msg;
    assert(proto_parse(buf, n, &msg) == 3);
    assert(strcmp(msg.argv[0], "REGISTER") == 0);
    assert(strcmp(msg.argv[1], "quang") == 0);
    assert(strcmp(msg.argv[2], "123456") == 0);

    char small[5];
    assert(proto_format(small, sizeof(small), 3, args) == -1);
    char empty[] = "";
    assert(proto_parse(empty, 0, &msg) == -1);

    char reply[] = "ERR|unknown_cmd";
    assert(proto_parse(reply, (int)strlen(reply), &msg) == 2);
    assert(strcmp(msg.argv[0], "ERR") == 0);
    assert(strcmp(msg.argv[1], "unknown_cmd") == 0);
    
    char with_newlines[] = "LOGIN|quang|abc123\r\n";

    assert(proto_parse(with_newlines,
                   (int)strlen(with_newlines), &msg) == 3);

    assert(strcmp(msg.argv[0], "LOGIN") == 0);
    assert(strcmp(msg.argv[1], "quang") == 0);
    assert(strcmp(msg.argv[2], "abc123") == 0);
    puts("PASS: test_proto");
    return 0;
}
