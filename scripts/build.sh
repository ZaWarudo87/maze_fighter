#!/bin/bash
# Build Docker images for maze_fighter

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

cd "$PROJECT_DIR"

echo "=========================================="
echo "Building maze_fighter Docker images..."
echo "=========================================="

# Build server image
echo ""
echo "[1/2] Building server image..."
docker build -t maze_fighter_server -f docker/Dockerfile.server .

# Build client image
echo ""
echo "[2/2] Building client image..."
docker build -t maze_fighter_client -f docker/Dockerfile.client .

echo ""
echo "=========================================="
echo "Build complete!"
echo "=========================================="
echo ""
echo "Images created:"
docker images | grep maze_fighter
