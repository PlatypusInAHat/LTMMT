#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
mkdir -p bin
CFLAGS="-std=c11 -Wall -Wextra -O2 -Iinclude"
LDFLAGS="-lws2_32 -lbcrypt"

COMMON="common/net.c common/proto.c common/util.c common/storage.c common/store_api.c"
SERVER_SRC="server/main.c server/dispatch.c server/session.c server/auth.c server/places.c server/friends.c server/tags.c server/activity.c"

echo "[build] server"
gcc $CFLAGS $SERVER_SRC $COMMON -o bin/server.exe $LDFLAGS
echo "[build] client"
gcc $CFLAGS client/main.c common/net.c common/proto.c -o bin/client.exe -lws2_32
echo "OK -> bin/"
