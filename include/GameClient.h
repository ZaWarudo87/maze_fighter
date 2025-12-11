#ifndef GAMECLIENT_H
#define GAMECLIENT_H

#include <termios.h>
#include <unistd.h>
#include <string>
#include <vector>
#include <tuple>

#include "SocketWrap.h"
#include "Map.h"
#include "CharacterManager.h"
#include "ItemManager.h"
#include "Renderer.h"
#include "InputManager.h"

class GameClient : public SocketWrap{
private:
    int sockfd, tcp_port, udp_port, map_width, map_height;
    struct sockaddr_in tcp_servaddr, udp_servaddr;
    std::string nickname, server_ip;
    static struct termios oldt;
    static volatile sig_atomic_t shutdown_flag;

    // 遊戲相關成員
    Map game_map;
    CharacterManager characterManager;
    ItemManager itemManager;
    Renderer renderer;
    InputManager inputManager;
    int localPlayerID;
    int currentTick;
    bool gameRunning;
    bool game_initialized;

    static void restore_terminal();
    void set_terminal();
    
    // 渲染方法
    void initRender();
    void clearRender();
    void renderGame();
    void drawHUD();
    void drawFooter();
    void renderGameState(const std::string& state_data);
    void renderMapData(const std::string& map_data, int width, int height);
    void renderCharacters(const std::vector<std::tuple<int, int, int, bool, bool, int>>& char_states);
    void renderDirtyTiles(const std::vector<std::tuple<int, int, char>>& dirty_tiles);
    void clearCharacterAt(int x, int y);  // 清除某位置的角色顯示
    void renderset();

    // 追蹤角色上一幀位置 (id, x, y, alive, stunned, gemCount)
    std::vector<std::tuple<int, int, int, bool, bool, int>> prevCharStates;
    // 儲存玩家名稱（按 ID 排序）
    std::vector<std::string> playerNames;
    // 本地玩家的 inventory（item 類型: 0=unknown, 1=bomb, 2=dart）
    std::vector<int> localInventory;
    int localSelectedIndex;
    int mapWidth, mapHeight;
    
    // 解析方法
    void parseInitState(const std::string& data);
    void parseGameState(const std::string& data);
    void parseDeltaState(const std::string& data);  // 增量更新解析

public:
    GameClient(std::string s = "127.0.0.1", int p = PORT, std::string n = "nickname", bool d = 0, bool sd = 0):
        server_ip(s), tcp_port(p), nickname(n), localPlayerID(-1), currentTick(0), gameRunning(false), game_initialized(false), localSelectedIndex(0), mapWidth(0), mapHeight(0) {
            SocketWrap::shutdown_flag = &shutdown_flag;
            debug = d;
            so_debug = sd;
        }
    ~GameClient() { disconnect(); }

    void connect_tcp();
    void connect_udp();
    void disconnect();
};

#endif