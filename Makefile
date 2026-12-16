CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -O2 -Iinclude
LDFLAGS = -lws2_32 -lbcrypt
CLIENT_LDFLAGS = -lws2_32

COMMON_SRC = common/net.c common/proto.c common/util.c common/storage.c common/store_api.c
SERVER_SRC = server/main.c server/dispatch.c server/session.c server/auth.c server/places.c server/friends.c server/tags.c server/activity.c $(COMMON_SRC)
CLIENT_SRC = client/menu.c common/net.c common/proto.c

BIN = bin

all: $(BIN)/server.exe $(BIN)/client.exe

$(BIN)/server.exe: $(SERVER_SRC) | $(BIN)
	$(CC) $(CFLAGS) $(SERVER_SRC) -o $@ $(LDFLAGS)

$(BIN)/client-gui.exe: $(CLIENT_SRC) client/window.h client/validate.h | $(BIN)
	$(CC) $(CFLAGS) -DLOCATION_GUI $(CLIENT_SRC) -o $@ -mwindows $(CLIENT_LDFLAGS) -lgdi32

$(BIN)/client.exe: $(CLIENT_SRC) client/validate.h | $(BIN)
	$(CC) $(CFLAGS) $(CLIENT_SRC) -o $@ $(CLIENT_LDFLAGS)

$(BIN):
	mkdir -p $(BIN)

clean:
	rm -rf $(BIN) data

.PHONY: all clean
