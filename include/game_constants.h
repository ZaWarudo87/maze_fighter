#ifndef GAME_CONSTANTS_H
#define GAME_CONSTANTS_H

// Network settings
#define DEFAULT_PORT 8888
#define MAX_PLAYERS 4
#define BUFFER_SIZE 4096

// Game settings
#define MAP_WIDTH 40
#define MAP_HEIGHT 25
#define INVENTORY_SIZE 5
#define GEMS_TO_WIN 5
#define BOMB_RADIUS 2  // Radius 2 = diameter 5
#define DART_RANGE 5
#define BOMB_TIMER 3000  // milliseconds
#define STUN_DURATION 5000  // milliseconds

// Map tiles
#define TILE_EMPTY ' '
#define TILE_WALL '#'
#define TILE_SPAWN 'S'
#define TILE_GEM 'G'
#define TILE_BOMB_ITEM 'B'
#define TILE_DART_ITEM 'D'

// Player states
#define PLAYER_ALIVE 0
#define PLAYER_DEAD 1
#define PLAYER_STUNNED 2

// Item types
#define ITEM_NONE 0
#define ITEM_BOMB 1
#define ITEM_DART 2

#endif
