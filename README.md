# Maze Fighter

This is our final project for the course Intro. to Network Programming.

## Game Description

Maze Fighter is a multiplayer online game similar to Bomberman. Players compete to collect gems while avoiding bombs and using items strategically to defeat opponents.

### Game Objectives
- **Primary Goal**: Collect 5 gems before other players
- **Secondary Goal**: Be the last player standing

### Game Rules

#### Initial Setup
- **Map**: Randomly generated maze with spawn points, gems, and items (displayed with box-drawing characters)
- **Players**: 4 players per game, each with 5 inventory slots

#### Gameplay Mechanics

**Movement**
- Use arrow keys to move up, down, left, and right
- Players automatically pick up items when walking over them

**Inventory Management**
- 5 inventory slots for items
- Use A/D keys to select different inventory slots
- Press Space to use or place the selected item
- Press S to drop the selected item

**Items**

1. **Bombs** (B)
   - Place with Space key
   - Explodes after 3 seconds
   - Creates a cross-shaped explosion with radius of 2 cells (diameter of 5)
   - Players hit by explosion are eliminated

2. **Blow Darts** (D)
   - Shoot with Space key
   - Stuns the first player hit
   - Loses power after traveling 5 cells
   - Stunned players cannot move for 5 seconds

**Gems**
- Collect gems by walking over them
- Gems do not occupy inventory space
- First player to collect 5 gems wins

**Win Conditions**
- Collect 5 gems, OR
- Be the last player alive

## Building the Project

### Requirements
- C++ compiler with C++11 support (g++)
- Linux/Unix system (for socket and terminal APIs)
- Make

### Compilation

```bash
make
```

This will create two executables:
- `maze_fighter_server` - Game server
- `maze_fighter_client` - Game client

To clean build files:
```bash
make clean
```

## Running the Game

### Starting the Server

```bash
./maze_fighter_server [port]
```

Default port is 8888 if not specified.

Example:
```bash
./maze_fighter_server 9000
```

The server will wait for 4 players to connect before starting the game.

### Starting the Client

```bash
./maze_fighter_client [host] [port] [player_name]
```

If player_name is not provided, you will be prompted to enter it.

Example:
```bash
./maze_fighter_client 127.0.0.1 9000 Player1
```

Default host is 127.0.0.1 and default port is 8888.

## Controls

- **Arrow Keys**: Move player (Up, Down, Left, Right)
- **A Key**: Select previous inventory slot
- **D Key**: Select next inventory slot
- **Space**: Use/place selected item
- **S Key**: Drop selected item
- **Q or ESC**: Quit game

## Architecture

### Server-Client Design
- **Server**: Manages game state, processes player actions, handles collisions and game logic
- **Client**: Handles user input and displays game state

### Network Protocol
- TCP socket communication
- Binary protocol with message headers
- Server broadcasts game state to all clients at 60 FPS

### Game State Management
- Server maintains authoritative game state
- Clients send action requests to server
- Server validates and processes all actions
- Server broadcasts updated state to all clients

## Project Structure

```
maze_fighter/
├── include/                    # Header files
│   ├── game_constants.h       # Game configuration constants
│   ├── protocol.h             # Network protocol definitions
│   ├── maze_generator.h       # Maze generation class
│   └── game_state.h           # Game state management
├── src/
│   ├── common/                # Shared code
│   │   ├── maze_generator.cpp # Maze generation implementation
│   │   └── game_state.cpp     # Game logic implementation
│   ├── server/                # Server code
│   │   └── server.cpp         # Server main and network handling
│   └── client/                # Client code
│       └── client.cpp         # Client main and rendering
├── Makefile                   # Build configuration
└── README.md                  # This file
```

## Features

- Random maze generation using recursive backtracking
- Real-time multiplayer (4 players)
- Inventory system with multiple item types
- Bomb placement and explosion mechanics
- Blow dart projectile system
- Player stunning mechanics
- Gem collection tracking
- Win condition detection
- Console-based rendering with Unicode box-drawing characters
- Non-blocking input handling

## Technical Details

### Maze Generation
- Uses recursive backtracking algorithm
- Creates connected paths throughout the map
- Places spawn points in corners
- Randomly distributes gems and items

### Game Loop
- Server runs at ~60 FPS
- Client renders at ~60 FPS
- Non-blocking I/O for network and input
- Efficient poll-based event handling

### Network Communication
- TCP/IP sockets for reliable communication
- Message-based protocol with type identification
- Player state synchronization
- Map state updates

## License

See LICENSE file for details.
