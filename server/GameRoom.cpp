#include "GameRoom.h"
#include <sstream>
#include <algorithm>

GameRoom::GameRoom() : game_running(false), currentTick(0) {
}

GameRoom::~GameRoom() {
}

void GameRoom::add_player(int tcp_fd, struct sockaddr_in addr, std::string nickname){
    timeval current_time;
    gettimeofday(&current_time, 0);
    PlayerInfo info;
    info.addr = addr;
    info.nickname = nickname;
    info.last_active_time = current_time;
    info.alive = true;
    info.rank = 0;
    info.character_id = -1;  // 尚未分配角色
    player_fds[tcp_fd] = info;
}

void GameRoom::remove_player(int tcp_fd){
    player_fds.erase(tcp_fd);
}

// ============================================================
// Game Initialization
// ============================================================

void GameRoom::initGame(){
    currentTick = 0;
    game_running = false;
    
    // 生成地圖
    game_map.generate();
    
    // 為每個玩家創建角色
    int player_id = 0;
    for(auto& [tcp_fd, pinfo] : player_fds){
        addPlayerCharacter(player_id, pinfo.nickname);
        pinfo.character_id = player_id;
        pinfo.alive = true;
        pinfo.rank = 0;
        player_id++;
    }
    
    // 如果玩家數量不足，添加 Bot
    int total_players = player_fds.size();
    if(total_players < 4){
        addBots(4 - total_players);
    }
    
    // 初始化角色位置
    characterManager.init(game_map);
    
    // 生成道具
    makeItems();
}

void GameRoom::startGame(){
    game_running = true;
    currentTick = 0;
}

void GameRoom::makeItems(){
    auto tiles = game_map.getEmptyTiles(GEM, &characterManager);
    if(!tiles.empty()){
        itemManager.makeItem(ItemType::GEM, tiles);
    }
    
    tiles = game_map.getEmptyTiles(BOMB, &characterManager);
    if(!tiles.empty()){
        itemManager.makeItem(ItemType::BOMB, tiles);
    }
    
    tiles = game_map.getEmptyTiles(DART, &characterManager);
    if(!tiles.empty()){
        itemManager.makeItem(ItemType::DART, tiles);
    }
}

void GameRoom::addPlayerCharacter(int player_id, const std::string& nickname){
    // 為玩家創建角色，初始位置由 characterManager.init() 決定
    // nickname 會在 PlayerInfo 中保存，這裡只需創建角色
    Player* player = new Player(0, 0, player_id);
    characterManager.addCharacter(player);
}

void GameRoom::addBots(int num_bots){
    int start_id = player_fds.size();
    for(int i = 0; i < num_bots; i++){
        Bot* bot = new Bot(start_id + i, "Bot_" + std::to_string(i));
        characterManager.addCharacter(bot);
    }
}

// ============================================================
// Game Loop and Updates
// ============================================================

void GameRoom::tick(){
    if(!game_running) return;
    
    currentTick++;
    updateGameState();
    checkVictoryCondition();
}

void GameRoom::updateGameState(){
    // 先更新所有道具（火焰擴散、飛鏢移動等）
    // 這樣角色更新時才能檢測到飛鏢的新位置
    std::vector<Tile*> updatedTiles = itemManager.updateAll(game_map, currentTick);
    
    // 將 ItemManager 返回的 dirty tiles 加入列表
    for(auto* tile : updatedTiles){
        if(tile){
            markDirtyTile(tile->getX(), tile->getY());
        }
    }
    // ==========================================================
    // [新增] 被動碰撞檢測：檢查是否有道具（如飛鏢）剛好飛到了角色身上
    // ==========================================================
    auto& allChars = characterManager.getAll(); // 假設你有這個接口獲取所有角色
    for (auto* character : allChars) {
        // 跳過已死亡角色
        if (character->getLives() <= 0) continue;

        Tile* tile = game_map.getTile(character->getX(), character->getY());
        if (!tile) continue;

        Item* item = tile->getGroundItem();
        if (item && item->isActive()) {
            // 檢查是否被飛鏢擊中
            if (item->getType() == ItemType::DART) {
                // 觸發暈眩
                character->setStunned(true);
                // 飛鏢停止飛行 (或銷毀，視遊戲設計而定)
                item->setActive(false);
                
                // 標記需要重繪，確保客戶端看到飛鏢消失/擊中效果
                markDirtyTile(character->getX(), character->getY());
            }
        }
    }
    // 再更新所有角色（檢查火焰傷害、飛鏢碰撞等）
    characterManager.updateAll(game_map, currentTick);
}

void GameRoom::markDirtyTile(int x, int y){
    // 避免重複添加
    for(const auto& [dx, dy] : dirtyTiles){
        if(dx == x && dy == y) return;
    }
    dirtyTiles.push_back({x, y});
}

void GameRoom::checkVictoryCondition(){
    int alive_count = getAlivePlayers();
    if(alive_count <= 1){
        game_running = false;
    }
}

int GameRoom::getAlivePlayers() const{
    int count = 0;
    for(const auto& [tcp_fd, pinfo] : player_fds){
        if(pinfo.alive){
            count++;
        }
    }
    return count;
}

// ============================================================
// Player Actions
// ============================================================

void GameRoom::processPlayerAction(int tcp_fd, char action){
    auto it = player_fds.find(tcp_fd);
    if(it == player_fds.end()) return;
    
    int char_id = it->second.character_id;
    if(char_id < 0) return;
    
    Character* character = characterManager.getPlayer_ID(char_id);
    if(!character || character->getLives() <= 0) return;
    
    // 更新玩家活躍時間
    gettimeofday(&it->second.last_active_time, 0);
    
    // 處理不同的動作
    switch(action){
        case 'w': case 'W':
        case 'a': case 'A':
        case 's': case 'S':
        case 'd': case 'D':
            handlePlayerMove(char_id, action);
            break;
        case '1': case '2': case '3': case '4': case '5':
            handlePlayerItemSelect(char_id, action - '1');
            break;
        case 'f': case 'F':
        case ' ':
            handlePlayerItemUse(char_id, action);
            break;
        default:
            break;
    }
}

void GameRoom::handlePlayerMove(int character_id, char key){
    Character* player = characterManager.getPlayer_ID(character_id);
    if(!player || player->getLives() <= 0 || player->isStunned()) return;
    
    int ox = player->getX();
    int oy = player->getY();
    
    player->move(key);
    
    Tile* newLoc = game_map.getTile(player->getX(), player->getY());
    if(newLoc && !newLoc->isBlocked()){
        // 標記舊位置需要重繪
        markDirtyTile(ox, oy);
        // 標記新位置需要重繪
        markDirtyTile(player->getX(), player->getY());
        
        // 檢查是否有道具
        Item* groundItem = newLoc->getGroundItem();
        if(groundItem){
            // 如果是飛行中的 dart，角色應該被暈眩
            if(groundItem->getType() == ItemType::DART && groundItem->isActive()){
                groundItem->setActive(false);  // 停止飛行
                player->setStunned(true);
                // dart 停在原地可供拾取
            }
            // 如果是火焰，角色死亡
            else if(groundItem->getType() == ItemType::FIRE){
                // Character::update 會處理死亡
            }
            // 否則嘗試拾取
            else if(newLoc->getStat() == TileStat::Item && player->getInventoryCount() < MAX_INVENTORY){
                player->pickItem(newLoc->takeGroundItem());
            }
        }
    } else {
        // 移動被阻擋，恢復位置
        player->setPosition(ox, oy);
    }
}

void GameRoom::handlePlayerItemSelect(int character_id, int item_index){
    Character* player = characterManager.getPlayer_ID(character_id);
    if(!player || player->getLives() <= 0) return;
    
    if(item_index >= 0 && item_index < player->getInventoryCount()){
        player->selectItem(item_index);
    }
}

void GameRoom::handlePlayerItemUse(int character_id, char action){
    Character* player = characterManager.getPlayer_ID(character_id);
    if(!player || player->getLives() <= 0 || player->isStunned()) return;
    
    Tile* current_tile = game_map.getTile(player->getX(), player->getY());
    if(!current_tile) return;
    
    switch(action){
        case ' ':  // 丟棄道具
            player->dumpItem(current_tile);
            break;
        case 'f': case 'F':  // 使用道具
        {
            Item* item = player->getItem();
            if(item){
                item->setPosition(player->getX(), player->getY());
                current_tile->setGroundItem(item);
                
                std::vector<Tile*> affected_tiles = game_map.getAffectedTiles(current_tile);
                player->useItem(item, currentTick, affected_tiles);
            }
            break;
        }
    }
}

Character* GameRoom::getPlayerCharacter(int tcp_fd){
    auto it = player_fds.find(tcp_fd);
    if(it == player_fds.end()) return nullptr;
    
    int char_id = it->second.character_id;
    if(char_id < 0) return nullptr;
    
    return characterManager.getPlayer_ID(char_id);
}

// ============================================================
// Game State Serialization
// ============================================================

std::string GameRoom::serializeInitState(){
    std::stringstream ss;
    
    // 格式：INIT|map_width,map_height|map_data|player_count|player1_id,x,y,name|...|items_data
    ss << "INIT|";
    
    // 地圖尺寸
    int mapW = game_map.getGridWidth();
    int mapH = game_map.getGridHeight();
    ss << mapW << "," << mapH << "|";
    
    // 地圖數據：每個 tile 用一個字符表示
    // '#' = 牆, ' ' = 空地, 'o' = 道具
    for(int y = 0; y < mapH; ++y){
        for(int x = 0; x < mapW; ++x){
            Tile* t = game_map.getTile(x, y);
            if(!t){
                ss << ' ';
            } else if(t->isBlocked()){
                ss << '#';
            } else if(t->getGroundItem()){
                Item* item = t->getGroundItem();
                switch(item->getType()){
                    case ItemType::GEM: ss << 'g'; break;
                    case ItemType::BOMB: ss << 'b'; break;
                    case ItemType::DART: ss << 'd'; break;
                    case ItemType::FIRE: ss << 'f'; break;
                    default: ss << 'o'; break;
                }
            } else {
                ss << ' ';
            }
        }
    }
    ss << "|";
    
    // 玩家數量
    ss << player_fds.size() << "|";
    
    // 玩家資訊
    for(auto& [tcp_fd, pinfo] : player_fds){
        if(pinfo.character_id >= 0){
            Character* c = characterManager.getPlayer_ID(pinfo.character_id);
            if(c){
                ss << pinfo.character_id << "," << c->getX() << "," << c->getY() 
                   << "," << pinfo.nickname << "|";
            }
        }
    }
    
    ss << "\n";
    return ss.str();
}

std::string GameRoom::serializeGameState(){
    std::stringstream ss;
    
    // 格式：UPDATE|tick|alive_count|map_data|char1_id,x,y,lives,stunned,facing|...|ITEMS|item1_type,x,y,active|...
    ss << "UPDATE|";
    ss << currentTick << "|";
    ss << getAlivePlayers() << "|";
    
    // 地圖數據（僅傳送有變化的部分或完整地圖）
    int mapW = game_map.getGridWidth();
    int mapH = game_map.getGridHeight();
    for(int y = 0; y < mapH; ++y){
        for(int x = 0; x < mapW; ++x){
            Tile* t = game_map.getTile(x, y);
            if(!t){
                ss << ' ';
            } else if(t->isBlocked()){
                ss << '#';
            } else if(t->getGroundItem()){
                Item* item = t->getGroundItem();
                switch(item->getType()){
                    case ItemType::GEM: ss << 'g'; break;
                    case ItemType::BOMB: ss << 'b'; break;
                    case ItemType::DART: ss << 'd'; break;
                    case ItemType::FIRE: ss << 'f'; break;
                    default: ss << 'o'; break;
                }
            } else {
                ss << ' ';
            }
        }
    }
    ss << "|";
    
    // 角色狀態（包含所有角色，包括 Bot）
    auto& allChars = characterManager.getAll();
    ss << allChars.size() << "|";
    for(auto* c : allChars){
        ss << c->getId() << "," << c->getX() << "," << c->getY() 
           << "," << c->getLives() << "," << (c->isStunned() ? 1 : 0) << "|";
    }
    
    ss << "\n";
    return ss.str();
}

std::string GameRoom::serializeIncrementalState(){
    std::stringstream ss;
    
    // 格式：DELTA|tick|alive_count|dirty_count|x1,y1,tile_char|x2,y2,tile_char|...|char_count|char1_id,x,y,lives,stunned|...
    ss << "DELTA|";
    ss << currentTick << "|";
    ss << getAlivePlayers() << "|";
    
    // Dirty tiles 數量和內容
    ss << dirtyTiles.size() << "|";
    
    for(const auto& [x, y] : dirtyTiles){
        Tile* t = game_map.getTile(x, y);
        char tile_char = ' ';
        if(!t){
            tile_char = ' ';
        } else if(t->isBlocked()){
            tile_char = '#';
        } else if(t->getGroundItem()){
            Item* item = t->getGroundItem();
            switch(item->getType()){
                case ItemType::GEM: tile_char = 'g'; break;
                case ItemType::BOMB: tile_char = 'b'; break;
                case ItemType::DART: tile_char = item->isActive() ? 'D' : 'd'; break;  // 'D' = active dart
                case ItemType::FIRE: tile_char = 'f'; break;
                default: tile_char = 'o'; break;
            }
        }
        ss << x << "," << y << "," << tile_char << "|";
    }
    
    // 角色狀態（包含所有角色）
    // 格式：id,x,y,lives,stunned,gemCount,selectedIdx,invCount,inv1Type,inv2Type,...
    auto& allChars = characterManager.getAll();
    ss << allChars.size() << "|";
    for(auto* c : allChars){
        ss << c->getId() << "," << c->getX() << "," << c->getY() 
           << "," << c->getLives() << "," << (c->isStunned() ? 1 : 0)
           << "," << c->getGemCount()
           << "," << c->getSelectedItemIndex() << "," << c->getInventoryCount();
        // 加入 inventory 中每個 item 的類型
        const auto& inv = c->getInventory();
        for(const auto* item : inv){
            int itemType = 0;
            switch(item->getType()){
                case ItemType::BOMB: itemType = 1; break;
                case ItemType::DART: itemType = 2; break;
                default: itemType = 0; break;
            }
            ss << "," << itemType;
        }
        ss << "|";
    }
    
    ss << "\n";
    
    // 清除 dirty tiles
    dirtyTiles.clear();
    
    return ss.str();
}