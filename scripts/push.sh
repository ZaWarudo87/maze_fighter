#!/bin/bash
# Push maze_fighter images to Docker Hub
# Usage: ./push.sh <dockerhub_username>

set -e

if [ -z "$1" ]; then
    echo "Usage: $0 <dockerhub_username>"
    echo "Example: $0 zawarudo87"
    exit 1
fi

USERNAME=$1

echo "=========================================="
echo "Pushing images to Docker Hub..."
echo "Username: $USERNAME"
echo "=========================================="

# Tag images
echo ""
echo "[1/4] Tagging server image..."
docker tag maze_fighter_server ${USERNAME}/maze_fighter_server:latest

echo "[2/4] Tagging client image..."
docker tag maze_fighter_client ${USERNAME}/maze_fighter_client:latest

# Push images
echo ""
echo "[3/4] Pushing server image..."
docker push ${USERNAME}/maze_fighter_server:latest

echo "[4/4] Pushing client image..."
docker push ${USERNAME}/maze_fighter_client:latest

echo ""
echo "=========================================="
echo "Push complete!"
echo "=========================================="
echo ""
echo "To pull on another machine:"
echo "  docker pull ${USERNAME}/maze_fighter_server:latest"
echo "  docker pull ${USERNAME}/maze_fighter_client:latest"
