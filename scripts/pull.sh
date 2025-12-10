#!/bin/bash
# Pull maze_fighter images from Docker Hub
# Usage: ./pull.sh <dockerhub_username>

set -e

if [ -z "$1" ]; then
    echo "Usage: $0 <dockerhub_username>"
    echo "Example: $0 zawarudo87"
    exit 1
fi

USERNAME=$1

echo "=========================================="
echo "Pulling images from Docker Hub..."
echo "Username: $USERNAME"
echo "=========================================="

# Pull images
echo ""
echo "[1/2] Pulling server image..."
docker pull ${USERNAME}/maze_fighter_server:latest

echo ""
echo "[2/2] Pulling client image..."
docker pull ${USERNAME}/maze_fighter_client:latest

# Tag as local names
echo ""
echo "Tagging images with local names..."
docker tag ${USERNAME}/maze_fighter_server:latest maze_fighter_server
docker tag ${USERNAME}/maze_fighter_client:latest maze_fighter_client

echo ""
echo "=========================================="
echo "Pull complete!"
echo "=========================================="
echo ""
echo "Images available:"
docker images | grep maze_fighter
echo ""
echo "Run server: ./scripts/run_server.sh [port] [debug]"
echo "Run client: ./scripts/run_client.sh [server_ip] [port] [nickname]"
