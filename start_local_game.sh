#!/bin/bash
# Helper script to start a local game for testing

echo "Maze Fighter - Local Game Launcher"
echo "=================================="
echo ""
echo "This script will:"
echo "1. Start the game server"
echo "2. Help you open 4 client terminals"
echo ""

# Check if binaries exist
if [ ! -f "./maze_fighter_server" ] || [ ! -f "./maze_fighter_client" ]; then
    echo "Error: Game binaries not found. Please run 'make' first."
    exit 1
fi

# Start server in background
echo "Starting server on port 8888..."
./maze_fighter_server 8888 &
SERVER_PID=$!
sleep 1

echo ""
echo "Server started (PID: $SERVER_PID)"
echo ""
echo "Now you need to open 4 client terminals."
echo "Run the following command in each terminal:"
echo ""
echo "  ./maze_fighter_client 127.0.0.1 8888 <YourName>"
echo ""
echo "Example:"
echo "  Terminal 1: ./maze_fighter_client 127.0.0.1 8888 Player1"
echo "  Terminal 2: ./maze_fighter_client 127.0.0.1 8888 Player2"
echo "  Terminal 3: ./maze_fighter_client 127.0.0.1 8888 Player3"
echo "  Terminal 4: ./maze_fighter_client 127.0.0.1 8888 Player4"
echo ""
echo "Press Ctrl+C to stop the server when done."
echo ""

# Wait for Ctrl+C
trap "echo ''; echo 'Stopping server...'; kill $SERVER_PID 2>/dev/null; exit 0" INT
wait $SERVER_PID
