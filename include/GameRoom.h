#ifndef GAMEROOM_H
#define GAMEROOM_H

#include <map>
#include <string>
#include <utility>
#include <vector>
#include <memory>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>

// Game logic includes
#include "Map.h"
#include "CharacterManager.h"
#include "ItemManager.h"
#include "Character.h"
#include "Bot.h"
#include "Player.h"
#include "Item.h"
#include "Gem.h"
#include "Bomb.h"
#include "Blowdart.h"
#include "Fire.h"

struct PlayerInfo{
    struct sockaddr_in addr;
    std::string nickname;
    timeval last_active_time;
    bool alive;
    int rank;
    int character_id;  // 對應到 CharacterManager 中的角色 ID
    int prev_x, prev_y; // 上一幀位置（用於增量更新）
};

class GameRoom{
private:
    // Game state
    bool game_running;
    int currentTick;
    
    // Game components
    Map game_map;
    CharacterManager characterManager;
    ItemManager itemManager;
    
    // Dirty tiles for incremental updates
    std::vector<std::pair<int, int>> dirtyTiles;
    std::vector<std::tuple<int, int, int, int, bool>> prevCharStates; // id, x, y, lives, stunned
    
    // Game logic methods (server-side)
    void makeItems();
    void addPlayerCharacter(int player_id, const std::string& nickname);
    void addBots(int num_bots);
    void handlePlayerMove(int character_id, char key);
    void handlePlayerItemSelect(int character_id, int item_index);
    void handlePlayerItemUse(int character_id, char action);
    void updateGameState();
    void checkVictoryCondition();
    
public:
    std::map<int, PlayerInfo> player_fds; // {tcp_fd: PlayerInfo}

    GameRoom();
    ~GameRoom();

    // Player management
    void add_player(int tcp_fd, struct sockaddr_in addr, std::string nickname);
    void remove_player(int tcp_fd);
    
    // Game initialization and control
    void initGame();
    void startGame();
    void tick();  // 執行一個遊戲刻度的更新
    bool isGameRunning() const { return game_running; }
    void stopGame() { game_running = false; }
    
    // Player actions (called when receiving UDP commands)
    void processPlayerAction(int tcp_fd, char action);
    
    // Get game state for broadcasting to clients
    std::string serializeGameState();
    std::string serializeInitState();
    std::string serializeIncrementalState();  // 增量更新
    void clearDirtyTiles() { dirtyTiles.clear(); }
    void markDirtyTile(int x, int y);
    
    // Query methods
    int getAlivePlayers() const;
    int getCurrentTick() const { return currentTick; }
    Character* getPlayerCharacter(int tcp_fd);
};

#endif