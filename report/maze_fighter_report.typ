= Maze Fighter Project Report

= Introduction
Maze Fighter is a network-based multiplayer game project developed as part of the course requirements. The project aims to provide a real-time, interactive maze game experience where players can compete and cooperate in a dynamic environment. The team was divided into socket programming and gaming logic + rendering parts. 洪翠憶 mainly developed socket part and 龔文卉 majorly worked on gaming logic and rendering. The development and execution environment is primarily Linux Ubuntu 22.04 LTS (or you can just run our Docker), and the project requires POSIX-compliant system calls and C++11 support.

= Research Methods and Design
The project is architected with a clear separation between the Server and Client programs. The Server is responsible for managing game rooms, player connections, and synchronizing game state. It handles TCP connections for reliable communication and uses UDP for real-time updates if needed. The Client manages user input, rendering, and communicates with the server to receive game state updates and send player actions. The interaction protocol is based on custom-encoded messages, typically using JSON-like or binary formats for efficiency. Exception handling is implemented to manage network disconnections, invalid data, and unexpected client/server terminations, ensuring the system remains stable and user-friendly.

== Detailed Module Logic and File Responsibilities

=== Client Side

- main.cpp: Entry point. Parses command-line arguments (server IP, port, nickname), creates a GameClient object, sets up signal handling, and starts the TCP connection. All user interaction and game loop are managed by GameClient.

- GameClient.cpp/h:
  - Handles all client logic, including:
    - TCP/UDP socket management (connects to server, sends/receives game data)
    - Maintains local game state (map, characters, items)
    - Handles user input (via InputManager), updates local state, and sends actions to server
    - Receives and parses server messages (initialization, state updates, game events)
    - Calls Renderer to update the terminal display
    - Manages local player inventory, item usage, and HUD
    - Ensures terminal settings are restored on exit

=== Server Side

- main.cpp: Entry point. Sets up the GameServer, listens for incoming TCP connections, and manages the main accept loop. Handles SIGINT for graceful shutdown.

- GameServer.cpp/h:
  - Manages the player queue and game room assignment:
    - Accepts new TCP connections, asks for nickname, and stores player info
    - When enough players are ready, assigns them to a game room and forks a child process
    - Handles both TCP and UDP communication (UDP for in-game real-time updates)
    - Cleans up finished rooms and handles player disconnects

- GameRoom.cpp/h:
  - Represents a single game session (room):
    - Initializes the map, characters, and items for each game
    - Tracks all players (TCP fd, nickname, alive/dead, rank, character id)
    - Handles all in-game logic: movement, item usage, collision, win/lose conditions
    - Receives player actions via UDP, validates and applies them, updates state
    - Broadcasts updated game state to all clients in the room
    - Handles player death, victory, and room dissolve

- Bot.cpp/h:
  - Implements simple AI for bot players (moves randomly or by simple rules)
  - Bots fill empty slots if fewer than 4 human players join
  - We haven't implemented this due to time constraints

=== Core Game Logic (lib/)

- Game.cpp/h:
  - Orchestrates the main game loop: initialization, per-tick updates, rendering, and input handling
  - Calls CharacterManager, ItemManager, and Renderer as needed
  - Handles game start/end, player addition, and bot logic

- CharacterManager.cpp/h:
  - Manages all characters (players):
    - Adds/removes characters, initializes positions, updates all characters each tick
    - Handles movement, status (alive, stunned), and rendering

- Map.cpp/h:
  - Generates the maze layout (randomized), manages all tiles
  - Provides tile lookup, empty tile search, and item placement
  - Supports item dropping and tile status updates

- ItemManager.cpp/h:
  - Manages all in-game items (gems, bombs, darts, fire):
    - Creates items at random/strategic locations
    - Updates item state each tick (e.g., bomb fuse, dart movement, fire duration)
    - Handles item pickup, usage, and removal

- Tile.cpp/h:
  - Represents a single cell in the maze (empty, wall, box, item, explosion)
  - Tracks contained item, supports rendering and state changes

- Character.cpp/h:
  - Implements player logic: movement, facing, inventory, item usage, status
  - Handles picking up and using items, being stunned, dying, and rendering

- InputManager.cpp/h:
  - Provides cross-platform (POSIX/Windows) non-blocking input
  - Supports key classification and mapping (WASD/arrows)

- Renderer.cpp/h:
  - Handles all terminal rendering: maze, characters, items, HUD, and effects
  - Uses ANSI escape codes for color and cursor control

=== Data Flow and Protocol

- The server and client communicate using a custom protocol over TCP (for lobby, room assignment) and UDP (for in-game actions and state updates).
- Messages include player actions, map state, character state, and game events (death, win, dissolve).
- The protocol is designed for low latency and robustness, with error handling for disconnects and invalid data.

=== Game Loop and Logic

- Each game tick (about every 15-20ms), the following occurs:
  - Server receives player actions, validates and applies them
  - Updates all characters and items (movement, status, effects)
  - Checks for collisions, item pickups, deaths, and win conditions
  - Broadcasts updated state to all clients
  - Clients receive state, update local display, and process user input

=== Exception Handling

- Both client and server handle network errors, invalid data, and unexpected disconnects gracefully
- The server can dissolve rooms and return players to the lobby if errors occur
- The client restores terminal state and provides user feedback on errors

= Results
The final product features a robust multiplayer maze game with real-time interaction, smooth rendering, and responsive controls. Key features include dynamic room management, real-time player synchronization, and a modular codebase that allows for easy extension. The game supports multiple concurrent players, provides clear feedback for network issues, and is designed for both local and remote execution via Docker.

= Conclusion
Through the development of Maze Fighter, the team gained valuable experience in network programming, concurrent system design, and cross-platform development. Challenges such as handling asynchronous network events, ensuring data consistency, and optimizing performance were overcome through iterative testing and code reviews. Future improvements may include implemented advanced gaming logics, enhanced graphics, AI-controlled bots, and support for additional platforms or mobile devices.

= References and Appendix
- #link("https://github.com/ZaWarudo87/maze_fighter")[_Maze Fighter GitHub Repository_]
- Course lecture notes and unp sample codes

---

The connection flow diagram is illustrated below:
#image("connection_flow.png")