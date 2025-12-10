#!/bin/bash
# Run maze_fighter server in Docker

set -e

PORT=8080

echo "=========================================="
echo "Starting maze_fighter server..."
echo "TCP Port: $PORT"
echo "UDP Ports: $((PORT + 10))-$((PORT + 42))"
echo "=========================================="

# Stop existing container if running
docker rm -f maze_fighter_server 2>/dev/null || true

# Run server (no arguments needed, uses defaults)
docker run -d \
    --name maze_fighter_server \
    -p ${PORT}:${PORT}/tcp \
    -p $((PORT + 10))-$((PORT + 42)):$((PORT + 10))-$((PORT + 42))/udp \
    maze_fighter_server

echo ""
echo "Server started! Container ID:"
docker ps --filter name=maze_fighter_server --format "{{.ID}}"
echo ""
echo "View logs with: docker logs -f maze_fighter_server"
echo "Stop with: docker stop maze_fighter_server"
