CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2 -Iinclude
LDFLAGS = -lws2_32

COMMON_SRC = common/net.c common/proto.c
SERVER_SRC = server/main.c $(COMMON_SRC)
CLIENT_SRC = client/main.c $(COMMON_SRC)

BIN = bin

all: $(BIN)/server.exe $(BIN)/client.exe

$(BIN)/server.exe: $(SERVER_SRC) | $(BIN)
	$(CC) $(CFLAGS) $(SERVER_SRC) -o $@ $(LDFLAGS)

$(BIN)/client.exe: $(CLIENT_SRC) | $(BIN)
	$(CC) $(CFLAGS) $(CLIENT_SRC) -o $@ $(LDFLAGS)

$(BIN):
	mkdir -p $(BIN)

clean:
	rm -rf $(BIN) data

.PHONY: all clean
