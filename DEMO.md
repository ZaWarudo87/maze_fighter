# Maze Fighter - Visual Demo

## Game Interface Example

This document shows what the game looks like when running.

### Client Display During Game

```
┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓
┃        1                               ┃
┃  # # # # # # # # # # # # # # # # # #  ┃
┃  #                                 #   ┃
┃  #   # # # #     # # # #   2       #  ┃
┃  #       #       #     #           #   ┃
┃  #   #   # # #   #     # # # # #   #  ┃
┃  #   #       #   #             #   #   ┃
┃  #   # # #   #   # # # #   #   #   #  ┃
┃  #       #   #           #   #     #   ┃
┃  # # #   #   # # # # # # #   # # # #  ┃
┃  #       #                   #         ┃
┃  #   # # # # # # # # # # #   #   # #  ┃
┃  #                       #       #     ┃
┃  # # # # #   # # # #     # # #   # #  ┃
┃          #   #     #   3     #   #     ┃
┃  # # #   #   #     # # # #   #   # #  ┃
┃      #   #   #             #   #   #   ┃
┃  #   #   #   # # # #   #   #   #   #  ┃
┃  #       #           #   #         #   ┃
┃  # # # # # # # # # # #   # # # # # #  ┃
┃                                     4  ┃
┃  # # # # # # # # # # # # # # # # # #  ┃
┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛

Player 1: Gems: 2/5 | Inventory: [*B* D - - -] | ALIVE
Player 2: Gems: 1/5 | Inventory: [- *-* B D -] | ALIVE
Player 3: Gems: 3/5 | Inventory: [B B *D* - -] | ALIVE
Player 4: Gems: 0/5 | Inventory: [- - - *-* -] | STUNNED

Controls: WASD=Move/Select, Space=Use Item, S=Drop, Q=Quit
```

### Legend

**Players:**
- `1`, `2`, `3`, `4` = Active players
- `X` = Dead player
- `Z` = Stunned player

**Map Elements:**
- ` ` (space) = Open walkable area
- `#` = Wall (impassable)

**Inventory Display:**
- `*` = Selected slot indicator
- `B` = Bomb
- `D` = Blow Dart
- `-` = Empty slot

### Example Game Scenarios

#### Scenario 1: Collecting Gems
```
Player 1 moves right → walks over gem → gem count increases
Player 1: Gems: 3/5 → 4/5
```

#### Scenario 2: Using a Bomb
```
Player 2 presses Space with bomb selected
→ Bomb placed at player's position
→ 3 second countdown begins
→ Explosion in cross pattern:

    X
    X
X X ☢ X X
    X
    X

→ Players in explosion radius are eliminated
```

#### Scenario 3: Shooting a Dart
```
Player 3 presses Space with dart selected
→ Dart shoots in direction
→ Travels up to 5 cells
→ Hits Player 4
→ Player 4 becomes stunned for 5 seconds
```

#### Scenario 4: Winning the Game
```
Player 1: Gems: 4/5
Player 1 collects final gem!
Player 1: Gems: 5/5

Game Ended!
Winner: Player 1
```

## Server Console Output

```
Maze Fighter Server
Waiting for 4 players...
New client connected: 4
Player Player1 joined (ID: 0)
New client connected: 5
Player Player2 joined (ID: 1)
New client connected: 6
Player Player3 joined (ID: 2)
New client connected: 7
Player Player4 joined (ID: 3)
Game Started!
...
Game ended. Winner: Player 0
```

## Client Connection Process

### Terminal 1 (Server):
```bash
$ ./maze_fighter_server
Server initialized on port 8888
Maze Fighter Server
Waiting for 4 players...
```

### Terminal 2 (Client 1):
```bash
$ ./maze_fighter_client 127.0.0.1 8888 Player1
Maze Fighter Client
Connecting to 127.0.0.1:8888
Connected to server
Waiting for players... (1/4)
```

### Terminal 3 (Client 2):
```bash
$ ./maze_fighter_client 127.0.0.1 8888 Player2
Connected to server
Waiting for players... (2/4)
```

### ... (Terminals 4 and 5 for Clients 3 and 4)

### When 4th player connects:
```
All clients display:
Game Started!
[Game map appears]
```

## Game Flow Diagram

```
1. Server Starts
   ↓
2. Wait for 4 Players
   ↓
3. All Players Connected
   ↓
4. Generate Random Maze
   ↓
5. Place Gems and Items
   ↓
6. Spawn Players at Corners
   ↓
7. Game Loop Starts (60 FPS)
   ├─→ Receive Player Input
   ├─→ Update Game State
   ├─→ Check Collisions
   ├─→ Update Bombs/Darts
   ├─→ Check Win Condition
   └─→ Broadcast State to Clients
   ↓
8. Player Collects 5 Gems OR Last Player Standing
   ↓
9. Game Ends
   ↓
10. Display Winner
```

## Network Message Flow

```
Client                          Server
  │                               │
  ├─────[MSG_CONNECT]────────────>│
  │     (player name)              │
  │                                │
  │<────[MSG_GAME_START]───────────┤
  │                                │
  ├─────[MSG_MOVE]───────────────>│
  │     (direction: UP)            │
  │                                │
  │<────[MSG_GAME_STATE]───────────┤
  │     (all players, map)         │
  │                                │
  ├─────[MSG_USE_ITEM]───────────>│
  │                                │
  │<────[MSG_GAME_STATE]───────────┤
  │                                │
  │<────[MSG_GAME_END]─────────────┤
  │     (winner: Player1)          │
```

## Gameplay Tips Visualization

### Good Bomb Placement
```
     #   #   #
     # 1 # 2 #
     #   X   #
     # 3 # 4 #
     #   #   #

Player 1 places bomb at X
→ Can hit multiple players
→ Controls chokepoint
```

### Dart Range
```
1 → → → → → (5 cells max)

If no wall/player hit within 5 cells, dart disappears
```

### Gem Collection Strategy
```
High-value area with 3 gems:
    G   G   G
    
Player should prioritize this area!
```

## System Requirements

- Linux/Unix operating system
- Terminal with UTF-8 support
- Network connectivity for multiplayer
- At least 4 terminal windows for local play

## Performance

- Server FPS: ~60
- Client FPS: ~60
- Network latency: Minimal (local network)
- CPU usage: Low
- Memory usage: < 5MB per process

Enjoy the game! 🎮
