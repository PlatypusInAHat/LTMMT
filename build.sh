#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
mkdir -p bin
CFLAGS="-std=c11 -Wall -Wextra -O2 -Iinclude"
LDFLAGS="-lws2_32"

COMMON="common/net.c common/proto.c"

echo "[build] server"
gcc $CFLAGS server/main.c $COMMON -o bin/server.exe $LDFLAGS
echo "[build] client"
gcc $CFLAGS client/main.c $COMMON -o bin/client.exe $LDFLAGS
echo "OK -> bin/"
