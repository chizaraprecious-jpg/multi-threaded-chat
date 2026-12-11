#!/bin/bash

# Stops script if compilation fails
set -e

# -Wall and -Wextra flags include common and additional compiler warnings respectively
# -g flag includes debugging information
gcc -Wall -Wextra -g -O1 -pthread -fsanitize=address chat_server.c worker.c clients.c udp.c -o chat_server
gcc -Wall -Wextra -g -pthread chat_client.c udp.c -o chat_client

# Run server in background
./chat_server &
SERVER_PID=$!

echo "Server pid: $SERVER_PID"