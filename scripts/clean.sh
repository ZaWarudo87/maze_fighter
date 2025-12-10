#!/bin/bash
# Clean up maze_fighter Docker resources

echo "=========================================="
echo "Cleaning up maze_fighter Docker resources..."
echo "=========================================="

# Stop and remove containers
echo ""
echo "Stopping containers..."
docker stop maze_fighter_server 2>/dev/null || true
docker rm maze_fighter_server 2>/dev/null || true

# Remove images (optional, uncomment if needed)
# echo ""
# echo "Removing images..."
# docker rmi maze_fighter_server 2>/dev/null || true
# docker rmi maze_fighter_client 2>/dev/null || true

echo ""
echo "Cleanup complete!"
echo ""
echo "To also remove images, run:"
echo "  docker rmi maze_fighter_server maze_fighter_client"
