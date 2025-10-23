#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

// Message types
enum MessageType {
    MSG_CONNECT = 1,
    MSG_DISCONNECT = 2,
    MSG_MOVE = 3,
    MSG_SELECT_ITEM = 4,
    MSG_USE_ITEM = 5,
    MSG_DROP_ITEM = 6,
    MSG_GAME_STATE = 7,
    MSG_GAME_START = 8,
    MSG_GAME_END = 9,
    MSG_PLAYER_JOIN = 10,
    MSG_PLAYER_LEAVE = 11
};

// Movement directions
enum Direction {
    DIR_UP = 0,
    DIR_DOWN = 1,
    DIR_LEFT = 2,
    DIR_RIGHT = 3
};

// Protocol structures
#pragma pack(push, 1)

typedef struct {
    uint8_t type;
    uint16_t length;
} MessageHeader;

typedef struct {
    MessageHeader header;
    char player_name[32];
} ConnectMessage;

typedef struct {
    MessageHeader header;
    uint8_t direction;
} MoveMessage;

typedef struct {
    MessageHeader header;
    int8_t delta;  // +1 for D key, -1 for A key
} SelectItemMessage;

typedef struct {
    MessageHeader header;
} UseItemMessage;

typedef struct {
    MessageHeader header;
} DropItemMessage;

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t state;  // alive, dead, stunned
    uint8_t inventory[5];
    uint8_t selected_slot;
    uint8_t gems_collected;
} PlayerState;

typedef struct {
    MessageHeader header;
    uint8_t player_count;
    PlayerState players[4];
    uint8_t map_update_flag;
    // Map data follows if map_update_flag is set
} GameStateMessage;

#pragma pack(pop)

#endif
