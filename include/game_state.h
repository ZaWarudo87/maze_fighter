#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "protocol.h"
#include "maze_generator.h"
#include <string>
#include <map>
#include <vector>
#include <chrono>

struct Player {
    int id;
    std::string name;
    int x, y;
    uint8_t state;
    uint8_t inventory[INVENTORY_SIZE];
    uint8_t selected_slot;
    uint8_t gems_collected;
    std::chrono::steady_clock::time_point stun_end_time;
};

struct Bomb {
    int x, y;
    int owner_id;
    std::chrono::steady_clock::time_point explode_time;
};

struct Dart {
    int x, y;
    uint8_t direction;
    int owner_id;
    int distance_traveled;
};

class GameState {
public:
    GameState();
    
    void initialize();
    int addPlayer(const std::string& name);
    void removePlayer(int player_id);
    bool movePlayer(int player_id, uint8_t direction);
    void selectItem(int player_id, int8_t delta);
    void useItem(int player_id);
    void dropItem(int player_id);
    void update();
    
    bool isGameStarted() const { return game_started; }
    bool isGameEnded() const { return game_ended; }
    int getWinnerId() const { return winner_id; }
    const std::map<int, Player>& getPlayers() const { return players; }
    const MazeGenerator& getMaze() const { return maze; }
    
    void serializeState(GameStateMessage& msg) const;
    
private:
    MazeGenerator maze;
    std::map<int, Player> players;
    std::vector<Bomb> bombs;
    std::vector<Dart> darts;
    int next_player_id;
    bool game_started;
    bool game_ended;
    int winner_id;
    std::chrono::steady_clock::time_point last_update;
    
    void checkCollisions();
    void updateBombs();
    void updateDarts();
    void checkWinCondition();
    void explodeBomb(const Bomb& bomb);
    void spawnRandomItem();
    bool isPositionFree(int x, int y) const;
};

#endif
