# Maze Fighter - Quick Start Guide

## Quick Start

### 1. Build the Game

```bash
make
```

### 2. Start the Server

Open a terminal and run:

```bash
./maze_fighter_server
```

The server will start on port 8888 and wait for 4 players to connect.

### 3. Connect Players

Open **4 separate terminals** and run the client in each:

**Terminal 1:**
```bash
./maze_fighter_client 127.0.0.1 8888 Player1
```

**Terminal 2:**
```bash
./maze_fighter_client 127.0.0.1 8888 Player2
```

**Terminal 3:**
```bash
./maze_fighter_client 127.0.0.1 8888 Player3
```

**Terminal 4:**
```bash
./maze_fighter_client 127.0.0.1 8888 Player4
```

Once all 4 players connect, the game will start automatically!

## Game Controls

### Movement
- **↑ (Up Arrow)**: Move up
- **↓ (Down Arrow)**: Move down
- **← (Left Arrow)**: Move left
- **→ (Right Arrow)**: Move right

### Inventory
- **A**: Select previous item in inventory (move selection left)
- **D**: Select next item in inventory (move selection right)
- **Space**: Use or place the currently selected item
- **S**: Drop the currently selected item on the ground

### Other
- **Q** or **ESC**: Quit the game

## Game Display

### Map Legend
- `1`, `2`, `3`, `4`: Players (numbered)
- `X`: Dead player
- `Z`: Stunned player
- Empty space: Walkable area
- `#`: Wall (impassable)

### Inventory Display
The inventory is shown at the bottom of the screen for each player:

```
Inventory: [*B* - D - - ]
            ^           ^
         Selected    Empty slot
```

- `B`: Bomb
- `D`: Blow Dart
- `-`: Empty slot
- `*`: Selected slot indicator

## Items

### Bombs (B)
- **Usage**: Place with Space key
- **Timer**: 3 seconds until explosion
- **Explosion**: Cross pattern (+ shape) with radius 2 (diameter 5 cells)
- **Effect**: Kills any player caught in the explosion
- **Strategy**: Use to eliminate opponents or control map areas

### Blow Darts (D)
- **Usage**: Shoot with Space key
- **Range**: 5 cells
- **Effect**: Stuns the first player hit for 5 seconds
- **Behavior**: Travels in a straight line, stops at walls
- **Strategy**: Use to temporarily disable opponents

## Winning the Game

There are two ways to win:

1. **Gem Victory**: Be the first player to collect 5 gems
2. **Survival Victory**: Be the last player alive

## Tips and Strategies

1. **Collect gems aggressively** - They spawn randomly on the map and are your primary win condition

2. **Manage your inventory** - You only have 5 slots, so prioritize:
   - Keep a mix of bombs and darts
   - Drop items you don't need (S key)

3. **Use bombs strategically**:
   - Block narrow passages
   - Control areas with multiple gems
   - Escape dangerous situations (place and run)

4. **Use darts for hit-and-run**:
   - Stun players who are close to collecting their 5th gem
   - Create opportunities to grab gems safely
   - Buy time to escape

5. **Avoid getting cornered** - Always plan escape routes

6. **Watch other players' gem counts** - Focus on players close to victory

7. **Use the 3-second bomb timer** - You have time to place and escape

8. **Learn the map** - The maze is random each game, but understanding layouts helps

## Troubleshooting

### Server won't start
- Check if port 8888 is already in use
- Try a different port: `./maze_fighter_server 9000`
- Make sure you have permission to bind to the port

### Client can't connect
- Make sure the server is running first
- Check that you're using the correct host and port
- For remote connections, use the server's IP address instead of 127.0.0.1

### Game looks distorted
- Make sure your terminal supports UTF-8/Unicode
- Try resizing your terminal window
- Some terminals may not display box-drawing characters correctly

### Input not working
- Make sure the terminal window has focus
- The game uses raw terminal mode for immediate input response

## Advanced Usage

### Running on Different Machines

**On the server machine:**
```bash
./maze_fighter_server
```

**On each client machine:**
```bash
./maze_fighter_client <server_ip> 8888 <your_name>
```

Replace `<server_ip>` with the server's IP address.

### Custom Port

**Server:**
```bash
./maze_fighter_server 9000
```

**Clients:**
```bash
./maze_fighter_client 127.0.0.1 9000 Player1
```

## Enjoy the Game!

May the best maze fighter win! 🎮💎
