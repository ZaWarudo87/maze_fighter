#!/bin/bash
# Run maze_fighter client in Docker
# Usage: ./run_client.sh <server_ip> <port> <nickname>

set -e

if [ $# -lt 3 ]; then
    echo "Usage: $0 <server_ip> <port> <nickname>"
    echo "Example: $0 127.0.0.1 8080 player1"
    exit 1
fi

SERVER_IP=$1
PORT=$2
NICKNAME=$3

echo "=========================================="
echo "Starting maze_fighter client..."
echo "Server: $SERVER_IP:$PORT"
echo "Nickname: $NICKNAME"
echo "=========================================="
echo ""

# Run client interactively with host network (needed for UDP)
docker run -it --rm \
    --network host \
    --name "maze_fighter_client_$$" \
    maze_fighter_client \
    ${SERVER_IP} ${PORT} ${NICKNAME}
