#include <arpa/inet.h>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <poll.h>
#include <sstream>
#include <thread>
#include <unistd.h>

#include "GameClient.h"

volatile sig_atomic_t GameClient::shutdown_flag = 0;
struct termios GameClient::oldt;

void GameClient::restore_terminal() {
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

void GameClient::set_terminal() {
    struct termios newt;
    tcgetattr(STDIN_FILENO, &oldt);      // 取得原本設定
    newt = oldt;

    newt.c_lflag &= ~(ICANON | ECHO);    // 關閉 canonical mode 和 echo
    newt.c_cc[VMIN] = 1;                 // 至少要有一個字元才回傳
    newt.c_cc[VTIME] = 0;                // 不用計時
    
    if(tcsetattr(STDIN_FILENO, TCSANOW, &newt) < 0){
        std::cerr << "Failed to set terminal attributes.\n";
    }

    atexit(restore_terminal);            // 程式結束時恢復終端機設定
    return;
}

void GameClient::connect_tcp(){
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if(sockfd < 0){
        std::cerr << "Failed to create socket.\n";
        exit(1);
    }

    bzero(&tcp_servaddr, sizeof(tcp_servaddr));
    tcp_servaddr.sin_family = AF_INET;
    tcp_servaddr.sin_port = htons(tcp_port);
    if(inet_pton(AF_INET, server_ip.c_str(), &tcp_servaddr.sin_addr) <= 0){
        std::cerr << "Invalid address.\n";
        exit(1);
    }

    if(connect(sockfd, (struct sockaddr*)&tcp_servaddr, sizeof(tcp_servaddr)) < 0){
        std::cerr << "Connection failed.\n";
        exit(1);
    }
    std::cout << "Connected to server " << server_ip << " on TCP port " << tcp_port << ".\nWait for other players to build a game room...\n";

    struct pollfd pfd;
    pfd.fd = sockfd;
    pfd.events = POLLIN;

    while(!shutdown_flag){
        int ret = poll(&pfd, 1, 500); // 500ms timeout to check shutdown_flag
        if(ret < 0){
            if(errno == EINTR) continue;
            std::cerr << "Poll error.\n";
            break;
        }
        if(ret == 0) continue; // Timeout, check shutdown_flag again

        if(!(pfd.revents & POLLIN)) continue;

        std::string msg = recv_tcp(sockfd);
        if(msg.empty()){
            std::cerr << "Server closed the connection.\n";
            break;
        }
        std::cout << "Received from TCP server: " << msg;

        std::stringstream ss(msg);
        int cmd;
        char ask;
        ss >> cmd;
        switch(cmd){
            case 0: // disconnect
                std::cout << "Server requested disconnection.\n";
                shutdown_flag = 1;
                break;
            case 1:
                send_tcp(sockfd, nickname + "\n");
                break;
            case 2:
                ss >> udp_port;
                std::cout << "A gaming room is ready at UDP port " << udp_port << ".\nDo you want to join? (y/n): ";
                std::cin >> ask;
                if(ask == 'y' || ask == 'Y')
                    send_tcp(sockfd, "1\n"); // Confirm receiving UDP port
                else
                    send_tcp(sockfd, "0\n"); // Decline
                break;
            case 4:
                std::cout << "Sorry, the room disbanded due to some players' disconnection.\nPlease wait for a new room...\n";
                break;
            case 5:
                std::cout << "All players are ready. Game is starting!\n";
                {
                    std::thread udp_thread(&GameClient::connect_udp, this);
                    udp_thread.detach();  // 讓執行緒獨立運行
                }
                break;
            default:
                std::cout << "Unknown command from server: " << cmd << "\n";
                break;
        }
    }
    std::cout << "Disconnecting...\n";
    close(sockfd);
}

void GameClient::connect_udp(){
    int udpfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(udpfd < 0){
        std::cerr << "Failed to create UDP socket.\n";
        return;
    }

    struct sockaddr_in udp_servaddr;
    bzero(&udp_servaddr, sizeof(udp_servaddr));
    udp_servaddr.sin_family = AF_INET;
    udp_servaddr.sin_port = htons(udp_port);
    if(inet_pton(AF_INET, server_ip.c_str(), &udp_servaddr.sin_addr) <= 0){
        std::cerr << "Invalid address.\n";
        close(udpfd);
        return;
    }

    if(debug) std::cerr << "[DEBUG] Sending nickname '" << nickname << "' to server UDP port " << udp_port << "\n";
    // Wait for server ready and set UDP socket
    usleep(100000);  // 100ms
    send_udp(udpfd, nickname + "\n", udp_servaddr);

    // Set non-blocking mode for input handling
    // int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    // fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
    set_terminal();

    struct pollfd fds[2];
    fds[0].fd = udpfd;
    fds[0].events = POLLIN;
    fds[1].fd = STDIN_FILENO;
    fds[1].events = POLLIN;

    std::cout << std::unitbuf;
    std::cout << "Game started! Use WASD to move, Q to quit.\n";
    std::cout.flush();

    bool game_active = true;  // In active gameplay
    bool in_end_screen = false;  // In death/win screen
    int my_rank = 0;

    while(!shutdown_flag){
        int ret = poll(fds, 2, 100); // 100ms timeout
        if(ret < 0){
            if(errno == EINTR) continue;
            std::cerr << "Poll error.\n";
            break;
        }

        // Handle UDP messages from server
        if(fds[0].revents & POLLIN){
            std::string msg = recv_udp(udpfd, udp_servaddr);
            if(debug) std::cerr << "Received from UDP server: " << msg;
            if(msg.empty()) continue;

            std::stringstream ss(msg);
            int cmd, remain;
            ss >> cmd;

            switch(cmd){
                case 0:
                    // Disconnect from server
                    std::cout << "Disconnected from game server.\n";
                    // fcntl(STDIN_FILENO, F_SETFL, flags);
                    restore_terminal();
                    close(udpfd);
                    return;
                case 3:
                    // Player died: "3 rank remain\n"
                    ss >> my_rank >> remain;
                    std::cout << "\033[2J\033[H"; // Clear screen
                    for(int y = 0; y < map_height; y++){
                        int row = MAP_TOP + y;
                        std::cout << "\033[" << row << ";1H";
                    }
                    std::cout << "You died! Rank: " << my_rank << "\n";
                    if(remain >= ROOM_PLAYER_NUM){
                        std::cout << "Press 'Q' to return to lobby, or you can just wait until all players are ready.\n";
                        game_active = false;
                        in_end_screen = true;
                    }else{
                        // 人數不夠，自動返回大廳
                        std::cout << "Not enough players to continue. Returning to lobby...\n";
                        send_udp(udpfd, "0\n", udp_servaddr);
                        send_tcp(sockfd, "2\n");
                        restore_terminal();
                        close(udpfd);
                        return;
                    }
                    break;
                case 4:
                    // Player won: "4 remain\n"
                    my_rank = 1;
                    ss >> remain;
                    std::cout << "\033[2J\033[H"; // Clear screen
                    for(int y = 0; y < map_height; y++){
                        int row = MAP_TOP + y;
                        std::cout << "\033[" << row << ";1H";
                    }
                    std::cout << "You won! Rank: " << my_rank << "\n";
                    if(remain >= ROOM_PLAYER_NUM){
                        std::cout << "Press 'A' to play again, 'Q' to return to lobby.\n";
                        game_active = false;
                        in_end_screen = true;
                    }else{
                        // 人數不夠，自動返回大廳
                        std::cout << "Not enough players to continue. Returning to lobby...\n";
                        send_udp(udpfd, "0\n", udp_servaddr);
                        send_tcp(sockfd, "2\n");
                        restore_terminal();
                        close(udpfd);
                        return;
                    }
                    break;
                case 6:
                    // Game state update: "6 <map_state>"
                    if(game_active){
                        // 安全地提取遊戲狀態（跳過 "6 "）
                        if(msg.length() <= 2){
                            if(debug) std::cerr << "[DEBUG] Empty game state message\n";
                            break;
                        }
                        std::string game_state = msg.substr(2);
                        
                        // 去除末尾換行符
                        while(!game_state.empty() && (game_state.back() == '\n' || game_state.back() == '\r'))
                            game_state.pop_back();
                        
                        if(debug) std::cerr << "[DEBUG] Game state: " << game_state.substr(0, 50) << "...\n";
                        
                        // 檢查是否為初始化狀態
                        if(game_state.length() >= 4 && game_state.substr(0, 4) == "INIT"){
                            parseInitState(game_state);
                        }
                        // 檢查是否為增量更新
                        else if(game_state.length() >= 5 && game_state.substr(0, 5) == "DELTA"){
                            parseDeltaState(game_state);
                        }
                        // 否則為完整更新狀態
                        else if(game_state.length() >= 6 && game_state.substr(0, 6) == "UPDATE"){
                            parseGameState(game_state);
                        }
                        // 如果尚未實現序列化，則顯示原始數據
                        else{
                            std::cout << "\033[2J\033[H"; // Clear screen
                            std::cout << "=== Maze Fighter - Game Room ===\n";
                            std::cout << "Controls: WASD=Move, F=UseItem, Space=PlaceBomb, Q=Quit\n\n";
                            std::cout << game_state;
                            std::cout << std::flush;
                        }
                    }
                    break;
                default:
                    std::cout << "Server: " << msg;
                    break;
            }
        }

        // Handle keyboard input
        if(fds[1].revents & POLLIN){
            char c;
            if(read(STDIN_FILENO, &c, 1) > 0){
                if(in_end_screen){
                    // Death/Win screen controls
                    switch(c){
                        case 'q': case 'Q':
                            // Return to lobby
                            send_udp(udpfd, "0\n", udp_servaddr);
                            send_tcp(sockfd, "2\n"); // Notify server to rejoin lobby
                            // fcntl(STDIN_FILENO, F_SETFL, flags);
                            restore_terminal();
                            close(udpfd);
                            return; // Go back to TCP lobby
                        case 'a': case 'A':
                            // Play again (only for winner)
                            send_udp(udpfd, "1\n", udp_servaddr);
                            game_active = true;
                            in_end_screen = false;
                            std::cout << "Waiting for other players...\n";
                            break;
                    }
                }else if(game_active){
                    // In-game controls
                    std::string cmd;
                    switch(c){
                        //-----------------------------------
                        // [TODO]: 更多種按鍵操作，請在這裡新增
                        //-----------------------------------
                        case 'w': case 'W': cmd = "w\n"; break;
                        case 's': case 'S': cmd = "s\n"; break;
                        case 'a': case 'A': cmd = "a\n"; break;
                        case 'd': case 'D': cmd = "d\n"; break;
                        case 'f': case 'F': cmd = "f\n"; break;
                        case ' ': cmd = " \n"; break;
                        case '1': cmd = "1\n"; break;
                        case '2': cmd = "2\n"; break;
                        case '3': cmd = "3\n"; break;
                        case '4': cmd = "4\n"; break;
                        case '5': cmd = "5\n"; break;
                        case 'q': case 'Q':
                            send_udp(udpfd, "0\n", udp_servaddr);
                            send_tcp(sockfd, "2\n");
                            // fcntl(STDIN_FILENO, F_SETFL, flags);
                            restore_terminal();
                            close(udpfd);
                            std::cout << "\033[2J\033[H"; // Clear screen
                            for(int y = 0; y < map_height; y++){
                                int row = MAP_TOP + y;
                                std::cout << "\033[" << row << ";1H";
                            }
                            std::cout << "You quit the game.\nWaiting for another room...\nYou can use Ctrl+C to exit the program.\n";
                            return;
                        default: continue;
                    }
                    send_udp(udpfd, cmd, udp_servaddr);
                }
            }
        }
    }

    // Restore stdin flags
    // fcntl(STDIN_FILENO, F_SETFL, flags);
    restore_terminal();
    close(udpfd);
}

void GameClient::disconnect(){
    //----------------------------------------------
    // 資源清理：恢復終端設定、顯示游標、清理畫面
    //----------------------------------------------
    
    // 恢復終端設定（避免重複恢復）
    static bool terminal_restored = false;
    if (!terminal_restored) {
        restore_terminal();
        terminal_restored = true;
    }
    
    // 顯示游標
    if(game_initialized){
        renderer.showCursor();
        renderer.clear();
    }

    if(!shutdown_flag){
        shutdown_flag = 1;
        if(sockfd > 0){
            send_tcp(sockfd, "0\n"); // Notify server about disconnection
            close(sockfd);
            sockfd = -1;
        }
    }
    
    std::cout << "Disconnected from server. Goodbye!\n" << std::flush;
}

// ============================================================
// Client-side Rendering Methods
// ============================================================

void GameClient::initRender(){
    if(game_initialized) return;
    
    renderer.clear();
    renderer.hideCursor();
    currentTick = 0;
    game_initialized = true;
}

void GameClient::clearRender(){
    renderer.showCursor();
    renderer.clear();
    game_initialized = false;
}

void GameClient::renderGame(){
    if(!game_initialized) return;
    
    // 繪製地圖
    renderer.drawMap(game_map);
    
    // 繪製 HUD
    drawHUD();
    
    // 繪製道具
    itemManager.renderAll();
    
    // 繪製角色
    characterManager.renderAll();
    
    // 繪製底部說明
    drawFooter();
}

void GameClient::drawHUD(){
    renderer.drawHUD(characterManager, game_map, currentTick);
}

void GameClient::drawFooter(){
    Character* localPlayer = characterManager.getPlayer_ID(localPlayerID);
    if(localPlayer){
        renderer.drawFooter(game_map, localPlayer);
    }
}

void GameClient::renderGameState(const std::string& state_data){
    parseGameState(state_data);
    renderGame();
}

// ============================================================
// Game State Parsing
// ============================================================

void GameClient::parseInitState(const std::string& data){
    try {
        // 格式：INIT|map_width,map_height|map_data|player_count|player1_id,x,y,name|...
        std::stringstream ss(data);
        std::string token;
        
        // Skip "INIT"
        std::getline(ss, token, '|');
        if(token != "INIT") return;
        
        // Parse map dimensions
        std::getline(ss, token, '|');
        if(token.empty()) return;
        
        // 找逗號位置
        size_t comma_pos = token.find(',');
        if(comma_pos == std::string::npos) return;
        
        std::string width_str = token.substr(0, comma_pos);
        std::string height_str = token.substr(comma_pos + 1);
        
        if(width_str.empty() || height_str.empty()) return;
        
        map_width = std::stoi(width_str);
        map_height = std::stoi(height_str);
        
        // Parse map data (地圖字符串)
        std::getline(ss, token, '|');
        std::string map_data = token;
        
        // Parse player count
        std::getline(ss, token, '|');
        // 去除換行符
        while(!token.empty() && (token.back() == '\n' || token.back() == '\r'))
            token.pop_back();
            
        if(token.empty()) return;
        
        int player_count = std::stoi(token);
        
        // 清空並預留名稱空間
        playerNames.clear();
        playerNames.resize(player_count, "");
        
        // Parse player info
        for(int i = 0; i < player_count; i++){
            std::getline(ss, token, '|');
            if(token.empty()) continue;
            
            // 去除換行符
            while(!token.empty() && (token.back() == '\n' || token.back() == '\r'))
                token.pop_back();
            if(token.empty()) continue;
            
            // Parse: id,x,y,name - 用 find 找逗號
            size_t pos1 = token.find(',');
            if(pos1 == std::string::npos) continue;
            size_t pos2 = token.find(',', pos1 + 1);
            if(pos2 == std::string::npos) continue;
            size_t pos3 = token.find(',', pos2 + 1);
            if(pos3 == std::string::npos) continue;
            
            int id = std::stoi(token.substr(0, pos1));
            std::string name = token.substr(pos3 + 1);
            
            // 儲存玩家名稱（按 ID 索引）
            if(id >= 0 && id < (int)playerNames.size()) {
                playerNames[id] = name;
            }
            
            // Check if this is the local player
            if(name == nickname){
                localPlayerID = id;
            }
        }
        
        // 生成本地地圖
        game_map.generate();
        
        // 記住地圖尺寸
        mapWidth = map_width;
        mapHeight = map_height;
        
        // Initialize rendering (會清除畫面)
        initRender();
        
        // 清除角色狀態追蹤
        prevCharStates.clear();
        
        // 渲染初始地圖數據
        renderMapData(map_data, map_width, map_height);
    } catch(const std::exception& e) {
        std::cerr << "[ERROR] parseInitState: " << e.what() << "\n";
    }
}

void GameClient::parseGameState(const std::string& data){
    try {
        // 格式：UPDATE|tick|alive_count|map_data|char_count|char1_id,x,y,lives,stunned|...
        std::stringstream ss(data);
        std::string token;
        
        // Skip "UPDATE"
        std::getline(ss, token, '|');
        if(token != "UPDATE") return;
        
        // Parse tick
        std::getline(ss, token, '|');
        if(token.empty()) { std::cerr << "[ERROR] Empty tick\n"; return; }
        currentTick = std::stoi(token);
        
        // Parse alive count
        std::getline(ss, token, '|');
        if(token.empty()) { std::cerr << "[ERROR] Empty alive count\n"; return; }
        // int alive_count = std::stoi(token); // 暫時不使用
        
        // Parse map data
        std::getline(ss, token, '|');
        std::string map_data = token;
        int map_width = game_map.getGridWidth();
        int map_height = game_map.getGridHeight();
        
        // 如果地圖尺寸為 0，嘗試從 map_data 推斷（假設是正方形）
        if(map_width <= 0 || map_height <= 0){
            int len = map_data.length();
            // 嘗試常見尺寸
            if(len == 21*21) { map_width = map_height = 21; }
            else if(len == 15*15) { map_width = map_height = 15; }
            else if(len == 25*25) { map_width = map_height = 25; }
            else {
                // 假設是正方形
                map_width = map_height = (int)sqrt(len);
            }
        }
        
        // Parse character count
        std::getline(ss, token, '|');
        if(token.empty()) { std::cerr << "[ERROR] Empty char count\n"; return; }
        int char_count = std::stoi(token);
        
        // 儲存角色位置用於渲染
        std::vector<std::tuple<int, int, int, bool, bool, int>> char_states; // id, x, y, alive, stunned, gemCount
        
        // Parse character states
        for(int i = 0; i < char_count; i++){
            std::getline(ss, token, '|');
            if(token.empty()) continue;
            
            // 去除可能的換行符
            while(!token.empty() && (token.back() == '\n' || token.back() == '\r'))
                token.pop_back();
            if(token.empty()) continue;
            
            std::stringstream char_ss(token);
            std::string part;
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int id = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int x = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int y = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int lives = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            bool stunned = (!part.empty() && std::stoi(part) != 0);
            
            // 解析 gemCount
            std::getline(char_ss, part, ',');
            int gemCount = part.empty() ? 0 : std::stoi(part);
            
            // 解析 selectedIndex 和 inventory
            std::getline(char_ss, part, ',');
            int selectedIdx = part.empty() ? 0 : std::stoi(part);
            
            std::getline(char_ss, part, ',');
            int invCount = part.empty() ? 0 : std::stoi(part);
            
            std::vector<int> inv;
            for(int j = 0; j < invCount; j++){
                std::getline(char_ss, part, ',');
                if(!part.empty()){
                    inv.push_back(std::stoi(part));
                }
            }
            
            // 如果是本地玩家，更新 inventory
            if(id == localPlayerID){
                localInventory = inv;
                localSelectedIndex = selectedIdx;
            }
            
            char_states.push_back({id, x, y, lives > 0, stunned, gemCount});
        }
    
        // 渲染遊戲畫面
        renderMapData(map_data, map_width, map_height);
        renderCharacters(char_states);
        
        // 渲染 HUD 和 Footer（含 inventory）
        renderer.drawHUDFromPacket(char_states, playerNames, mapWidth, currentTick);
        renderer.drawFooterSimple(mapWidth, mapHeight, localInventory, localSelectedIndex);
        
        // 保存角色狀態供下次比較
        prevCharStates = char_states;
    } catch(const std::exception& e) {
        std::cerr << "[ERROR] parseGameState exception: " << e.what() << "\n";
        std::cerr << "[ERROR] Data was: " << data.substr(0, 100) << "...\n";
    }
}

void GameClient::parseDeltaState(const std::string& data){
    try {
        // 格式：DELTA|tick|alive_count|dirty_count|x1,y1,tile_char|...|char_count|char1_id,x,y,lives,stunned|...
        std::stringstream ss(data);
        std::string token;
        
        // Skip "DELTA"
        std::getline(ss, token, '|');
        if(token != "DELTA") return;
        
        // Parse tick
        std::getline(ss, token, '|');
        if(token.empty()) return;
        currentTick = std::stoi(token);
        
        // Parse alive count (暫時不使用)
        std::getline(ss, token, '|');
        
        // Parse dirty tile count
        std::getline(ss, token, '|');
        if(token.empty()) return;
        int dirty_count = std::stoi(token);
        
        // 收集 dirty tiles
        std::vector<std::tuple<int, int, char>> dirty_tiles;
        for(int i = 0; i < dirty_count; i++){
            std::getline(ss, token, '|');
            if(token.empty()) continue;
            
            // Parse: x,y,tile_char
            size_t pos1 = token.find(',');
            if(pos1 == std::string::npos) continue;
            size_t pos2 = token.find(',', pos1 + 1);
            if(pos2 == std::string::npos) continue;
            
            int x = std::stoi(token.substr(0, pos1));
            int y = std::stoi(token.substr(pos1 + 1, pos2 - pos1 - 1));
            char tile_char = token.length() > pos2 + 1 ? token[pos2 + 1] : ' ';
            
            dirty_tiles.push_back({x, y, tile_char});
        }
        
        // Parse character count
        std::getline(ss, token, '|');
        if(token.empty()) return;
        int char_count = std::stoi(token);
        
        // Parse character states
        std::vector<std::tuple<int, int, int, bool, bool, int>> char_states; // id, x, y, alive, stunned, gemCount
        for(int i = 0; i < char_count; i++){
            std::getline(ss, token, '|');
            if(token.empty()) continue;
            
            // 去除換行符
            while(!token.empty() && (token.back() == '\n' || token.back() == '\r'))
                token.pop_back();
            if(token.empty()) continue;
            
            std::stringstream char_ss(token);
            std::string part;
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int id = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int x = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int y = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            if(part.empty()) continue;
            int lives = std::stoi(part);
            
            std::getline(char_ss, part, ',');
            bool stunned = (!part.empty() && std::stoi(part) != 0);
            
            // 解析 gemCount
            std::getline(char_ss, part, ',');
            int gemCount = part.empty() ? 0 : std::stoi(part);
            
            // 解析 selectedIndex 和 inventory
            std::getline(char_ss, part, ',');
            int selectedIdx = part.empty() ? 0 : std::stoi(part);
            
            std::getline(char_ss, part, ',');
            int invCount = part.empty() ? 0 : std::stoi(part);
            
            std::vector<int> inv;
            for(int j = 0; j < invCount; j++){
                std::getline(char_ss, part, ',');
                if(!part.empty()){
                    inv.push_back(std::stoi(part));
                }
            }
            
            // 如果是本地玩家，更新 inventory
            if(id == localPlayerID){
                localInventory = inv;
                localSelectedIndex = selectedIdx;
            }
            
            char_states.push_back({id, x, y, lives > 0, stunned, gemCount});
        }
        
        // 清除上一幀角色的舊位置
        for(const auto& prev : prevCharStates){
            int prev_x = std::get<1>(prev);
            int prev_y = std::get<2>(prev);
            clearCharacterAt(prev_x, prev_y);
        }
        
        // 渲染 dirty tiles
        renderDirtyTiles(dirty_tiles);
        
        // 渲染角色
        renderCharacters(char_states);
        
        // 更新 HUD 和 Footer（含 inventory）
        renderer.drawHUDFromPacket(char_states, playerNames, mapWidth, currentTick);
        renderer.drawFooterSimple(mapWidth, mapHeight, localInventory, localSelectedIndex);
        
        // 保存角色狀態供下次比較
        prevCharStates = char_states;
        
    } catch(const std::exception& e) {
        std::cerr << "[ERROR] parseDeltaState exception: " << e.what() << "\n";
    }
}

void GameClient::renderMapData(const std::string& map_data, int width, int height){
    // 直接使用 map_data 字符串繪製地圖
    // 格式：每個字符代表一個格子
    // '#' = 牆壁, ' ' = 空地, 'g' = 寶石, 'b' = 炸彈, 'd' = 飛鏢, 'f' = 火焰
    
    if((int)map_data.length() != width * height){
        // 地圖數據長度不匹配
        if(debug){
            std::cerr << "[DEBUG] Map data length mismatch: " << map_data.length() 
                      << " expected: " << width * height << "\n";
        }
        return;
    }
    
    // 記住地圖尺寸
    mapWidth = width;
    mapHeight = height;
    
    // 只在初次渲染時清除畫面（通過 initRender 已處理）
    // 不再每次都清除
    
    // 繪製地圖內容 (使用 RenderConfig.h 中的 MAP_TOP 和 TILE_WIDTH)
    const int MAP_TOP = 5;  // 地圖開始行
    const int TILE_WIDTH = 2;  // 每格寬度
    
    for(int y = 0; y < height; y++){
        int row = MAP_TOP + y;
        std::cout << "\033[" << row << ";1H";
        
        for(int x = 0; x < width; x++){
            char tile_char = map_data[y * width + x];
            
            switch(tile_char){
                case '#':  // 牆壁
                    std::cout << "\033[48;5;94m" << std::string(TILE_WIDTH, ' ') << "\033[0m";
                    break;
                case 'g':  // 寶石
                    std::cout << "\033[32m💎\033[0m";  // 綠色
                    break;
                case 'b':  // 炸彈
                    std::cout << "\033[31m💣\033[0m";  // 紅色
                    break;
                case 'd':  // 飛鏢（地上）
                    std::cout << "\033[33m🎯\033[0m";  // 黃色
                    break;
                case 'D':  // 飛鏢（飛行中）
                    std::cout << "\033[31m>>\033[0m";  // 紅色 >>
                    break;
                case 'f':  // 火焰
                    std::cout << "\033[41m" << std::string(TILE_WIDTH, ' ') << "\033[0m";  // 紅底
                    break;
                default:   // 空地
                    std::cout << std::string(TILE_WIDTH, ' ');
                    break;
            }
        }
    }
    
    // 繪製 HUD
    renderer.drawHUD(characterManager, game_map, currentTick);
    
    std::cout << std::flush;
}

void GameClient::renderCharacters(const std::vector<std::tuple<int, int, int, bool, bool, int>>& char_states){
    // char_states: id, x, y, alive, stunned, gemCount
    const int MAP_TOP = 5;
    const int TILE_WIDTH = 2;
    
    // 角色顏色（按 ID）
    const char* colors[] = {"\033[31m", "\033[32m", "\033[33m", "\033[34m"};  // 紅綠黃藍
    
    for(const auto& state : char_states){
        int id = std::get<0>(state);
        int x = std::get<1>(state);
        int y = std::get<2>(state);
        bool alive = std::get<3>(state);
        bool stunned = std::get<4>(state);
        
        if(!alive) continue;
        
        // 計算螢幕位置
        int row = MAP_TOP + y;
        int col = x * TILE_WIDTH + 1;
        
        // 移動到位置並繪製角色
        std::cout << "\033[" << row << ";" << col << "H";
        
        // 使用角色顏色
        const char* color = colors[id % 4];
        
        if(stunned){
            // 暈眩狀態用閃爍
            std::cout << "\033[5m" << color << "😵" << "\033[0m";
        } else if(id == localPlayerID){
            // 本地玩家加底線
            std::cout << "\033[4m" << color << "😊" << "\033[0m";
        } else {
            std::cout << color << "😊" << "\033[0m";
        }
    }
    
    std::cout << std::flush;
}

void GameClient::renderDirtyTiles(const std::vector<std::tuple<int, int, char>>& dirty_tiles){
    const int MAP_TOP = 5;
    const int TILE_WIDTH = 2;
    
    for(const auto& tile : dirty_tiles){
        int x = std::get<0>(tile);
        int y = std::get<1>(tile);
        char tile_char = std::get<2>(tile);
        
        int row = MAP_TOP + y;
        int col = x * TILE_WIDTH + 1;
        
        std::cout << "\033[" << row << ";" << col << "H";
        
        switch(tile_char){
            case '#':  // 牆壁
                std::cout << "\033[48;5;94m" << std::string(TILE_WIDTH, ' ') << "\033[0m";
                break;
            case 'g':  // 寶石
                std::cout << "\033[32m💎\033[0m";
                break;
            case 'b':  // 炸彈
                std::cout << "\033[31m💣\033[0m";
                break;
            case 'd':  // 飛鏢（地上）
                std::cout << "\033[33m🎯\033[0m";
                break;
            case 'D':  // 飛鏢（飛行中）
                std::cout << "\033[31m>>\033[0m";  // 紅色 >>
                break;
            case 'f':  // 火焰
                std::cout << "\033[41m" << std::string(TILE_WIDTH, ' ') << "\033[0m";
                break;
            default:   // 空地
                std::cout << std::string(TILE_WIDTH, ' ');
                break;
        }
    }
    
    std::cout << std::flush;
}

void GameClient::clearCharacterAt(int x, int y){
    // 清除某位置的角色顯示（重繪該 tile 的背景）
    const int MAP_TOP = 5;
    const int TILE_WIDTH = 2;
    
    int row = MAP_TOP + y;
    int col = x * TILE_WIDTH + 1;
    
    std::cout << "\033[" << row << ";" << col << "H";
    std::cout << std::string(TILE_WIDTH, ' ');
    std::cout << std::flush;
}