#!/bin/bash
# Stop maze_fighter server

echo "Stopping maze_fighter server..."
docker stop maze_fighter_server 2>/dev/null && echo "Server stopped." || echo "Server was not running."
docker rm maze_fighter_server 2>/dev/null || true
