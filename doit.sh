#!/bin/bash

# Stops script if compilation fails
set -e

rm -f iChat_*.txt

# -Wall and -Wextra flags include common and additional compiler warnings respectively
# -g flag includes debugging information
gcc -Wall -Wextra -g -pthread -I. tests/test_history.c history.c -o tests/test_history
./tests/test_history

gcc -Wall -Wextra -g -pthread -I. tests/test_activity.c activity.c -o tests/test_activity
./tests/test_activity

sleep 1

gcc -Wall -Wextra -Wshadow -g -O1 -pthread -fsanitize=address chat_server.c \
    worker.c chat_functions.c monitor.c activity.c history.c clients.c udp.c \
    -o chat_server

gcc -Wall -Wextra -g -pthread chat_client.c udp.c -o chat_client

# Run server in background
./chat_server &
SERVER_PID=$!

echo "Server pid: $SERVER_PID"