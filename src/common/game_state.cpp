#include "game_state.h"
#include <cstring>
#include <cstdlib>

GameState::GameState() 
    : maze(MAP_WIDTH, MAP_HEIGHT),
      next_player_id(0),
      game_started(false),
      game_ended(false),
      winner_id(-1) {
}

void GameState::initialize() {
    maze.generate();
    game_started = false;
    game_ended = false;
    winner_id = -1;
    last_update = std::chrono::steady_clock::now();
}

int GameState::addPlayer(const std::string& name) {
    if (players.size() >= MAX_PLAYERS) {
        return -1;
    }
    
    Player player;
    player.id = next_player_id++;
    player.name = name;
    player.state = PLAYER_ALIVE;
    player.gems_collected = 0;
    player.selected_slot = 0;
    memset(player.inventory, ITEM_NONE, INVENTORY_SIZE);
    
    // Get spawn point
    auto spawns = maze.getSpawnPoints();
    if (players.size() < spawns.size()) {
        player.x = spawns[players.size()].first;
        player.y = spawns[players.size()].second;
    } else {
        player.x = MAP_WIDTH / 2;
        player.y = MAP_HEIGHT / 2;
    }
    
    players[player.id] = player;
    
    // Start game when we have enough players
    if (players.size() == MAX_PLAYERS) {
        game_started = true;
    }
    
    return player.id;
}

void GameState::removePlayer(int player_id) {
    players.erase(player_id);
}

bool GameState::movePlayer(int player_id, uint8_t direction) {
    auto it = players.find(player_id);
    if (it == players.end()) return false;
    
    Player& player = it->second;
    
    // Check if player can move (not dead or stunned)
    if (player.state == PLAYER_DEAD) return false;
    
    auto now = std::chrono::steady_clock::now();
    if (player.state == PLAYER_STUNNED) {
        if (now < player.stun_end_time) {
            return false;  // Still stunned
        } else {
            player.state = PLAYER_ALIVE;  // Stun expired
        }
    }
    
    int new_x = player.x;
    int new_y = player.y;
    
    switch (direction) {
        case DIR_UP: new_y--; break;
        case DIR_DOWN: new_y++; break;
        case DIR_LEFT: new_x--; break;
        case DIR_RIGHT: new_x++; break;
    }
    
    // Check if new position is valid
    char tile = maze.getTile(new_x, new_y);
    if (tile == TILE_WALL) {
        return false;
    }
    
    // Move player
    player.x = new_x;
    player.y = new_y;
    
    // Check for item pickup
    if (tile == TILE_GEM) {
        player.gems_collected++;
        maze.setTile(new_x, new_y, TILE_EMPTY);
        checkWinCondition();
    } else if (tile == TILE_BOMB_ITEM) {
        // Add to inventory if space available
        for (int i = 0; i < INVENTORY_SIZE; i++) {
            if (player.inventory[i] == ITEM_NONE) {
                player.inventory[i] = ITEM_BOMB;
                maze.setTile(new_x, new_y, TILE_EMPTY);
                break;
            }
        }
    } else if (tile == TILE_DART_ITEM) {
        // Add to inventory if space available
        for (int i = 0; i < INVENTORY_SIZE; i++) {
            if (player.inventory[i] == ITEM_NONE) {
                player.inventory[i] = ITEM_DART;
                maze.setTile(new_x, new_y, TILE_EMPTY);
                break;
            }
        }
    }
    
    return true;
}

void GameState::selectItem(int player_id, int8_t delta) {
    auto it = players.find(player_id);
    if (it == players.end()) return;
    
    Player& player = it->second;
    
    // Cycle through inventory slots
    player.selected_slot = (player.selected_slot + delta + INVENTORY_SIZE) % INVENTORY_SIZE;
}

void GameState::useItem(int player_id) {
    auto it = players.find(player_id);
    if (it == players.end()) return;
    
    Player& player = it->second;
    
    if (player.state == PLAYER_DEAD) return;
    
    uint8_t item = player.inventory[player.selected_slot];
    if (item == ITEM_NONE) return;
    
    if (item == ITEM_BOMB) {
        // Place bomb at player position
        Bomb bomb;
        bomb.x = player.x;
        bomb.y = player.y;
        bomb.owner_id = player_id;
        bomb.explode_time = std::chrono::steady_clock::now() + 
                           std::chrono::milliseconds(BOMB_TIMER);
        bombs.push_back(bomb);
        
        // Remove from inventory
        player.inventory[player.selected_slot] = ITEM_NONE;
        
    } else if (item == ITEM_DART) {
        // Shoot dart in the direction player is facing (use last move direction)
        // For simplicity, use a default direction (right)
        Dart dart;
        dart.x = player.x;
        dart.y = player.y;
        dart.direction = DIR_RIGHT;  // Default direction
        dart.owner_id = player_id;
        dart.distance_traveled = 0;
        darts.push_back(dart);
        
        // Remove from inventory
        player.inventory[player.selected_slot] = ITEM_NONE;
    }
}

void GameState::dropItem(int player_id) {
    auto it = players.find(player_id);
    if (it == players.end()) return;
    
    Player& player = it->second;
    
    uint8_t item = player.inventory[player.selected_slot];
    if (item != ITEM_NONE) {
        // Drop item on map
        if (maze.getTile(player.x, player.y) == TILE_EMPTY) {
            if (item == ITEM_BOMB) {
                maze.setTile(player.x, player.y, TILE_BOMB_ITEM);
            } else if (item == ITEM_DART) {
                maze.setTile(player.x, player.y, TILE_DART_ITEM);
            }
        }
        player.inventory[player.selected_slot] = ITEM_NONE;
    }
}

void GameState::update() {
    if (!game_started || game_ended) return;
    
    auto now = std::chrono::steady_clock::now();
    
    // Update bombs
    updateBombs();
    
    // Update darts
    updateDarts();
    
    // Check collisions
    checkCollisions();
    
    // Spawn random items occasionally
    if (std::chrono::duration_cast<std::chrono::seconds>(now - last_update).count() > 5) {
        spawnRandomItem();
        last_update = now;
    }
}

void GameState::updateBombs() {
    auto now = std::chrono::steady_clock::now();
    
    for (auto it = bombs.begin(); it != bombs.end(); ) {
        if (now >= it->explode_time) {
            explodeBomb(*it);
            it = bombs.erase(it);
        } else {
            ++it;
        }
    }
}

void GameState::explodeBomb(const Bomb& bomb) {
    // Explosion in cross pattern
    int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    
    for (int i = 0; i < 4; i++) {
        for (int dist = 0; dist <= BOMB_RADIUS; dist++) {
            int x = bomb.x + dirs[i][0] * dist;
            int y = bomb.y + dirs[i][1] * dist;
            
            // Check if wall blocks explosion
            if (maze.getTile(x, y) == TILE_WALL) break;
            
            // Check if any player is hit
            for (auto& pair : players) {
                Player& player = pair.second;
                if (player.x == x && player.y == y && player.state == PLAYER_ALIVE) {
                    player.state = PLAYER_DEAD;
                }
            }
        }
    }
    
    checkWinCondition();
}

void GameState::updateDarts() {
    for (auto it = darts.begin(); it != darts.end(); ) {
        Dart& dart = *it;
        
        // Move dart
        switch (dart.direction) {
            case DIR_UP: dart.y--; break;
            case DIR_DOWN: dart.y++; break;
            case DIR_LEFT: dart.x--; break;
            case DIR_RIGHT: dart.x++; break;
        }
        
        dart.distance_traveled++;
        
        // Check if dart hit wall or exceeded range
        if (maze.getTile(dart.x, dart.y) == TILE_WALL || 
            dart.distance_traveled > DART_RANGE) {
            it = darts.erase(it);
            continue;
        }
        
        // Check if dart hit player
        bool hit = false;
        for (auto& pair : players) {
            Player& player = pair.second;
            if (player.id != dart.owner_id && 
                player.x == dart.x && player.y == dart.y &&
                player.state == PLAYER_ALIVE) {
                // Stun player
                player.state = PLAYER_STUNNED;
                player.stun_end_time = std::chrono::steady_clock::now() + 
                                      std::chrono::milliseconds(STUN_DURATION);
                hit = true;
                break;
            }
        }
        
        if (hit) {
            it = darts.erase(it);
        } else {
            ++it;
        }
    }
}

void GameState::checkCollisions() {
    // Already handled in updateBombs and updateDarts
}

void GameState::checkWinCondition() {
    if (game_ended) return;
    
    int alive_count = 0;
    int last_alive_id = -1;
    
    for (const auto& pair : players) {
        const Player& player = pair.second;
        
        // Check if player collected enough gems
        if (player.gems_collected >= GEMS_TO_WIN && player.state == PLAYER_ALIVE) {
            game_ended = true;
            winner_id = player.id;
            return;
        }
        
        if (player.state == PLAYER_ALIVE) {
            alive_count++;
            last_alive_id = player.id;
        }
    }
    
    // Check if only one player remains
    if (alive_count == 1) {
        game_ended = true;
        winner_id = last_alive_id;
    }
}

void GameState::spawnRandomItem() {
    int item_type = (rand() % 2) + 1;  // 1 = bomb, 2 = dart
    
    for (int tries = 0; tries < 10; tries++) {
        int x = rand() % MAP_WIDTH;
        int y = rand() % MAP_HEIGHT;
        
        if (maze.getTile(x, y) == TILE_EMPTY && isPositionFree(x, y)) {
            if (item_type == 1) {
                maze.setTile(x, y, TILE_BOMB_ITEM);
            } else {
                maze.setTile(x, y, TILE_DART_ITEM);
            }
            break;
        }
    }
}

bool GameState::isPositionFree(int x, int y) const {
    for (const auto& pair : players) {
        if (pair.second.x == x && pair.second.y == y) {
            return false;
        }
    }
    return true;
}

void GameState::serializeState(GameStateMessage& msg) const {
    msg.player_count = players.size();
    
    int idx = 0;
    for (const auto& pair : players) {
        const Player& player = pair.second;
        msg.players[idx].x = player.x;
        msg.players[idx].y = player.y;
        msg.players[idx].state = player.state;
        memcpy(msg.players[idx].inventory, player.inventory, INVENTORY_SIZE);
        msg.players[idx].selected_slot = player.selected_slot;
        msg.players[idx].gems_collected = player.gems_collected;
        idx++;
    }
    
    msg.map_update_flag = 0;  // We'll send full map periodically
}
