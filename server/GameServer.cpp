#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <poll.h>
#include <set>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>


#include "GameServer.h"

// Helper macros if not already defined in a utils header
#ifndef WNOHANG
#define WNOHANG 1
#endif

#define IDLE_TIMEOUT 60   // 1 minute idle timeout
#define GAME_TICK_MS 15   // 15ms game tick

// Static member definition
std::set<pid_t> GameServer::game_rooms;
volatile sig_atomic_t GameServer::shutdown_flag = 0;

void GameServer::sig_chld(int signo){
    pid_t pid;
    int stat;
    // Note: Only use async-signal-safe functions here!
    // Do NOT use std::cout, std::cerr, or any C++ I/O in signal handlers.
    while((pid = waitpid(-1, &stat, WNOHANG)) > 0) {}
}

void GameServer::build_tcp(){
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if(listenfd < 0){
        std::cerr << "Failed to create TCP socket.\n";
        exit(1);
    }

    int opt = 1;
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port = htons(port);

    if(bind(listenfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0){
        std::cerr << "Failed to bind TCP socket.\n";
        exit(1);
    }

    if(listen(listenfd, backlog) < 0){
        std::cerr << "Failed to listen on TCP socket.\n";
        exit(1);
    }

    if(signal(SIGCHLD, sig_chld) == SIG_ERR){
        std::cerr << "Failed to set signal handler for SIGCHLD.\n";
        exit(1);
    }

    int udp_port = 0;
    timeval wait_start_time;
    bool waiting_for_confirm = false;
    int confirm_start_idx = 0; // 開始等待確認的 index

    std::cout << "Server is running on port " << port << "...\n";
    while(!shutdown_flag){
        // 建立 poll array: listenfd + in_game_players + 所有 waiting_room 玩家
        std::vector<struct pollfd> poll_fds;
        struct pollfd pfd;
        pfd.fd = listenfd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        poll_fds.push_back(pfd);

        // 記錄 in_game_players 在 poll_fds 中的起始位置
        int in_game_start_idx = 1;

        // 加入 in_game_players 到 poll
        for(auto& igp : in_game_players){
            pfd.fd = igp.tcp_fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            poll_fds.push_back(pfd);
        }

        // 記錄 waiting_room 玩家在 poll_fds 中的起始位置
        int waiting_room_start_idx = poll_fds.size();

        // 加入所有 waiting_room 玩家到 poll（隨時偵測斷線）
        for(auto& wp : waiting_room){
            pfd.fd = wp.tcp_fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            poll_fds.push_back(pfd);
        }

        if(poll(poll_fds.data(), poll_fds.size(), 1000) < 0){
            if(errno == EINTR)
                continue;
            std::cerr << "Poll error.\n";
            continue;
        }

        // 處理 in_game_players 返回大廳的請求 ("2\n")
        for(int i = in_game_players.size() - 1; i >= 0; --i){
            int poll_idx = in_game_start_idx + i;
            if(poll_idx >= (int)poll_fds.size()) continue;
            struct pollfd& p = poll_fds[poll_idx];
            
            if(p.revents & (POLLERR | POLLHUP | POLLNVAL)){
                // 玩家斷線，移除
                if(debug) std::cerr << "[DEBUG] In-game player " << in_game_players[i].nickname << " disconnected\n";
                close(in_game_players[i].tcp_fd);
                in_game_players.erase(in_game_players.begin() + i);
            }else if(p.revents & POLLIN){
                std::string msg = recv_tcp(p.fd);
                if(msg.empty()){
                    // 空訊息，視為斷線
                    if(debug) std::cerr << "[DEBUG] In-game player " << in_game_players[i].nickname << " sent empty, disconnecting\n";
                    close(in_game_players[i].tcp_fd);
                    in_game_players.erase(in_game_players.begin() + i);
                }else if(msg == "2\n" || msg == "2"){
                    // 玩家要返回大廳排隊
                    if(debug) std::cerr << "[DEBUG] Player " << in_game_players[i].nickname << " returning to lobby\n";
                    WaitingPlayer wp;
                    wp.tcp_fd = in_game_players[i].tcp_fd;
                    wp.addr = in_game_players[i].addr;
                    wp.nickname = in_game_players[i].nickname;
                    wp.confirmed = false;
                    waiting_room.push_back(wp);
                    in_game_players.erase(in_game_players.begin() + i);
                }else{
                    // 其他訊息，忽略
                    if(debug) std::cerr << "[DEBUG] In-game player " << in_game_players[i].nickname << " sent unknown msg: " << msg << "\n";
                }
            }
        }

        // 處理 waiting_room 玩家斷線（隨時偵測）
        bool waiting_room_changed = false;
        for(int i = waiting_room.size() - 1; i >= 0; --i){
            int poll_idx = waiting_room_start_idx + i;
            if(poll_idx >= (int)poll_fds.size()) continue;
            struct pollfd& p = poll_fds[poll_idx];
            
            if(p.revents & (POLLERR | POLLHUP | POLLNVAL)){
                // 玩家斷線
                if(debug) std::cerr << "[DEBUG] Waiting player " << waiting_room[i].nickname << " disconnected\n";
                
                // 如果正在等待確認且是確認中的玩家，需要解散房間
                if(waiting_for_confirm && i >= confirm_start_idx && i < confirm_start_idx + ROOM_PLAYER_NUM){
                    for(int j = confirm_start_idx; j < confirm_start_idx + ROOM_PLAYER_NUM && j < (int)waiting_room.size(); ++j){
                        if(j != i){
                            send_tcp(waiting_room[j].tcp_fd, "4\n");
                            waiting_room[j].confirmed = false;
                        }
                    }
                    waiting_for_confirm = false;
                }
                
                close(waiting_room[i].tcp_fd);
                waiting_room.erase(waiting_room.begin() + i);
                waiting_room_changed = true;
            }else if(p.revents & POLLIN){
                std::string msg = recv_tcp(p.fd);
                if(msg.empty()){
                    // 空訊息，視為斷線
                    if(debug) std::cerr << "[DEBUG] Waiting player " << waiting_room[i].nickname << " sent empty, disconnecting\n";
                    
                    if(waiting_for_confirm && i >= confirm_start_idx && i < confirm_start_idx + ROOM_PLAYER_NUM){
                        for(int j = confirm_start_idx; j < confirm_start_idx + ROOM_PLAYER_NUM && j < (int)waiting_room.size(); ++j){
                            if(j != i){
                                send_tcp(waiting_room[j].tcp_fd, "4\n");
                                waiting_room[j].confirmed = false;
                            }
                        }
                        waiting_for_confirm = false;
                    }
                    
                    close(waiting_room[i].tcp_fd);
                    waiting_room.erase(waiting_room.begin() + i);
                    waiting_room_changed = true;
                }else if(waiting_for_confirm && i >= confirm_start_idx && i < confirm_start_idx + ROOM_PLAYER_NUM){
                    // 正在等待確認的玩家回應
                    if(msg == "1\n" || msg == "1"){
                        waiting_room[i].confirmed = true;
                        if(debug) std::cerr << "[DEBUG] Player " << waiting_room[i].nickname << " confirmed\n";
                    }else{
                        // 無效回應（例如拒絕），解散房間
                        if(debug) std::cerr << "[DEBUG] Player " << waiting_room[i].nickname << " declined or invalid response: " << msg << "\n";
                        for(int j = confirm_start_idx; j < confirm_start_idx + ROOM_PLAYER_NUM && j < (int)waiting_room.size(); ++j){
                            if(j != i){
                                send_tcp(waiting_room[j].tcp_fd, "4\n");
                                waiting_room[j].confirmed = false;
                            }
                        }
                        close(waiting_room[i].tcp_fd);
                        waiting_room.erase(waiting_room.begin() + i);
                        waiting_for_confirm = false;
                        waiting_room_changed = true;
                    }
                }else{
                    // 其他情況（排隊中但不在確認階段），忽略訊息
                    if(debug) std::cerr << "[DEBUG] Waiting player " << waiting_room[i].nickname << " sent msg (ignored): " << msg << "\n";
                }
            }
        }
        if(waiting_room_changed) continue; // 重新建立 poll array

        // 檢查 waiting room timeout (60 秒內沒收齊 4 個 "1\n")
        if(waiting_for_confirm){
            timeval now_time;
            gettimeofday(&now_time, 0);
            if(now_time.tv_sec - wait_start_time.tv_sec >= IDLE_TIMEOUT){
                // Timeout: 已確認的放回繼續等，沒確認的踢掉
                for(int i = confirm_start_idx + ROOM_PLAYER_NUM - 1; i >= confirm_start_idx; --i){
                    if(i >= (int)waiting_room.size()) continue;
                    if(waiting_room[i].confirmed){
                        waiting_room[i].confirmed = false;
                        send_tcp(waiting_room[i].tcp_fd, "4\n"); // 通知房間解散
                    }else{
                        send_tcp(waiting_room[i].tcp_fd, "4\n");
                        close(waiting_room[i].tcp_fd);
                        waiting_room.erase(waiting_room.begin() + i);
                    }
                }
                waiting_for_confirm = false;
            }
        }

        // 檢查是否所有 4 人都確認了
        if(waiting_for_confirm){
            bool all_confirmed = true;
            for(int i = confirm_start_idx; i < confirm_start_idx + ROOM_PLAYER_NUM && i < (int)waiting_room.size(); ++i){
                if(!waiting_room[i].confirmed){
                    all_confirmed = false;
                    break;
                }
            }

            if(all_confirmed){
                if(debug) std::cerr << "[DEBUG] All players confirmed, creating game room\n";
                GameRoom room;
                int tcp_fds[ROOM_PLAYER_NUM];
                for(int i = 0; i < ROOM_PLAYER_NUM; ++i){
                    int idx = confirm_start_idx + i;
                    tcp_fds[i] = waiting_room[idx].tcp_fd;
                    room.add_player(waiting_room[idx].tcp_fd, waiting_room[idx].addr, waiting_room[idx].nickname);
                    if(debug){
                        char ip_str[INET_ADDRSTRLEN];
                        inet_ntop(AF_INET, &waiting_room[idx].addr.sin_addr, ip_str, INET_ADDRSTRLEN);
                        std::cerr << "[DEBUG] Adding player " << waiting_room[idx].nickname 
                                  << " IP=" << ip_str << ":" << ntohs(waiting_room[idx].addr.sin_port) << "\n";
                    }
                }

                // 通知進入房間 "5\n"
                if(debug) std::cerr << "[DEBUG] Sending '5\\n' to all players, then forking for UDP port " << udp_port << "\n";
                for(int i = 0; i < ROOM_PLAYER_NUM; ++i)
                    send_tcp(tcp_fds[i], "5\n");

                // Fork 出遊戲房間
                pid_t childpid = fork();
                if(childpid < 0){
                    std::cerr << "Fork error. errno=" << errno << "\n";
                    for(int i = 0; i < ROOM_PLAYER_NUM; ++i){
                        send_tcp(tcp_fds[i], "4\n");
                        waiting_room[confirm_start_idx + i].confirmed = false;
                    }
                }else if(childpid == 0){
                    // Child: close listenfd and tcp_fds, run UDP game
                    if(debug) std::cerr << "[DEBUG] Child process started, pid=" << getpid() << "\n";
                    // Reset SIGINT to default in child - parent handles shutdown
                    signal(SIGINT, SIG_DFL);
                    close(listenfd);
                    for(int i = 0; i < ROOM_PLAYER_NUM; ++i)
                        close(tcp_fds[i]);
                    build_udp(udp_port, room);
                    if(debug) std::cerr << "[DEBUG] Child process exiting\n";
                    // Use _exit() to avoid calling destructors (which would call stop())
                    _exit(0);
                }else{
                    // Parent: 保留 tcp_fds 以便處理返回大廳，玩家移入 in_game_players
                    if(debug) std::cerr << "[DEBUG] Parent: forked child pid=" << childpid << "\n";
                    // Just track the child PID, don't store GameRoom (avoids copy issues)
                    game_rooms.insert(childpid);
                    // 把玩家加入 in_game_players
                    for(int i = 0; i < ROOM_PLAYER_NUM; ++i){
                        int idx = confirm_start_idx + i;
                        InGamePlayer igp;
                        igp.tcp_fd = waiting_room[idx].tcp_fd;
                        igp.addr = waiting_room[idx].addr;
                        igp.nickname = waiting_room[idx].nickname;
                        in_game_players.push_back(igp);
                        if(debug) std::cerr << "[DEBUG] Player " << igp.nickname << " moved to in_game_players\n";
                    }
                    waiting_room.erase(waiting_room.begin() + confirm_start_idx, 
                                       waiting_room.begin() + confirm_start_idx + ROOM_PLAYER_NUM);
                }
                waiting_for_confirm = false;
            }
        }

        // 處理新連線
        if(poll_fds[0].revents & POLLIN){
            clilen = sizeof(cliaddr);
            if((connfd = accept(listenfd, (struct sockaddr*)&cliaddr, &clilen)) >= 0){
                // 詢問暱稱: 發送 "1\n"
                send_tcp(connfd, "1\n");
                // 接收暱稱
                std::string nickname = recv_tcp(connfd);
                if(nickname.empty()){
                    close(connfd);
                }else{
                    if(nickname.back() == '\n')
                        nickname.pop_back();
                    WaitingPlayer wp;
                    wp.tcp_fd = connfd;
                    wp.addr = cliaddr;
                    wp.nickname = nickname;
                    wp.confirmed = false;
                    waiting_room.push_back(wp);
                }
            }
        }

        // 當 waiting_room 滿 4 人且沒有正在等待確認時，準備開房
        if(waiting_room.size() >= ROOM_PLAYER_NUM && !waiting_for_confirm){
            udp_port = port + 10 + udp_port_num;
            udp_port_num = (udp_port_num + 1) % max_room_id;

            confirm_start_idx = 0;
            // 通知遊戲房間 port "2 <port>\n"，等待玩家回應 "1\n"
            for(int i = 0; i < ROOM_PLAYER_NUM; ++i)
                send_tcp(waiting_room[i].tcp_fd, "2 " + std::to_string(udp_port) + "\n");
            gettimeofday(&wait_start_time, 0);
            waiting_for_confirm = true;
        }
    }
}

void GameServer::build_udp(int udp_port, GameRoom& room){
    if(debug) std::cerr << "[DEBUG] build_udp() called with port " << udp_port << "\n";
    
    int udpfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(udpfd < 0){
        std::cerr << "Failed to create UDP socket. errno=" << errno << "\n";
        return;
    }
    if(debug) std::cerr << "[DEBUG] UDP socket created, fd=" << udpfd << "\n";

    struct sockaddr_in udp_servaddr;
    bzero(&udp_servaddr, sizeof(udp_servaddr));
    udp_servaddr.sin_family = AF_INET;
    udp_servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    udp_servaddr.sin_port = htons(udp_port);

    if(bind(udpfd, (struct sockaddr*)&udp_servaddr, sizeof(udp_servaddr)) < 0){
        std::cerr << "Failed to bind UDP socket. errno=" << errno << "\n";
        close(udpfd);
        return;
    }
    if(debug) std::cerr << "[DEBUG] UDP socket bound to port " << udp_port << "\n";

    struct sockaddr_in cliaddr;
    socklen_t len;
    char buffer[MAXLINE];
    timeval st_time, now_time;

    struct pollfd pfd;
    pfd.fd = udpfd;
    pfd.events = POLLIN;
    bool game_running = true;

    // 建立 IP -> tcp_fd 的對照表 (用 IP 比對玩家)
    std::map<uint32_t, int> ip_to_tcp_fd;
    for(auto &[tcp_fd, pinfo] : room.player_fds){
        ip_to_tcp_fd[pinfo.addr.sin_addr.s_addr] = tcp_fd;
        if(debug){
            char ip_str[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &pinfo.addr.sin_addr, ip_str, INET_ADDRSTRLEN);
            std::cerr << "[DEBUG] Player " << pinfo.nickname << " IP=" << ip_str 
                      << " TCP_port=" << ntohs(pinfo.addr.sin_port) << "\n";
        }
    }

    // Helper lambda: 用 IP + Port 精確比對玩家，返回 tcp_fd (註冊完成後使用)
    auto find_player_fd_by_addr = [&](struct sockaddr_in &addr) -> int {
        for(auto &[tcp_fd, pinfo] : room.player_fds){
            if(pinfo.addr.sin_addr.s_addr == addr.sin_addr.s_addr &&
               pinfo.addr.sin_port == addr.sin_port){
                return tcp_fd;
            }
        }
        if(debug){
            char ip_str[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &addr.sin_addr, ip_str, INET_ADDRSTRLEN);
            std::cerr << "[DEBUG] Unknown player: " << ip_str << ":" << ntohs(addr.sin_port) << "\n";
        }
        return -1;
    };
    
    // Helper lambda: 用 IP + Port 精確比對玩家
    auto find_player_by_addr = [&](struct sockaddr_in &addr) -> PlayerInfo* {
        int fd = find_player_fd_by_addr(addr);
        if(fd >= 0){
            return &room.player_fds[fd];
        }
        return nullptr;
    };

    std::cout << "UDP game server started on port " << udp_port << "\n";
    if(debug) std::cerr << "[DEBUG] Entering game_running loop, player count=" << room.player_fds.size() << "\n";

    // --- 等待所有玩家發送 UDP 封包來註冊 (用 nickname 識別) ---
    int registered_count = 0;
    std::set<int> registered_tcp_fds;  // 用 tcp_fd 來追蹤哪些玩家已註冊
    timeval reg_start_time;
    gettimeofday(&reg_start_time, 0);
    
    if(debug) std::cerr << "[DEBUG] Waiting for " << ROOM_PLAYER_NUM << " players to register UDP...\n";
    
    while(registered_count < ROOM_PLAYER_NUM && !shutdown_flag){
        gettimeofday(&now_time, 0);
        if(now_time.tv_sec - reg_start_time.tv_sec >= 30){
            std::cerr << "UDP registration timeout. Only " << registered_count << " players registered.\n";
            close(udpfd);
            return;
        }

        int ret = poll(&pfd, 1, 1000);
        if(debug && ret == 0) std::cerr << "[DEBUG] poll timeout, still waiting... (" << registered_count << "/" << ROOM_PLAYER_NUM << ")\n";
        if(ret < 0){
            if(errno == EINTR) continue;
            if(debug) std::cerr << "[DEBUG] poll error, errno=" << errno << "\n";
            continue;
        }
        if(ret > 0 && (pfd.revents & POLLIN)){
            len = sizeof(cliaddr);
            ssize_t n = recvfrom(udpfd, buffer, MAXLINE, 0, (struct sockaddr*)&cliaddr, &len);
            if(debug){
                char ip_str[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &cliaddr.sin_addr, ip_str, INET_ADDRSTRLEN);
                std::cerr << "[DEBUG] recvfrom returned n=" << n << " from " << ip_str << ":" << ntohs(cliaddr.sin_port) << "\n";
            }
            if(n > 0){
                std::string recv_nickname(buffer, n);
                // 移除結尾的換行符
                while(!recv_nickname.empty() && (recv_nickname.back() == '\n' || recv_nickname.back() == '\r'))
                    recv_nickname.pop_back();
                
                if(debug) std::cerr << "[DEBUG] Received nickname: '" << recv_nickname << "'\n";
                
                // 用 nickname 找到對應的玩家
                bool found = false;
                for(auto &[tcp_fd, pinfo] : room.player_fds){
                    // 檢查這個 tcp_fd 是否已經註冊過
                    if(registered_tcp_fds.find(tcp_fd) != registered_tcp_fds.end())
                        continue;
                    
                    // 檢查 nickname 是否匹配
                    if(pinfo.nickname == recv_nickname){
                        // 更新 UDP 地址 (IP + port)
                        pinfo.addr = cliaddr;
                        registered_tcp_fds.insert(tcp_fd);
                        ++registered_count;
                        found = true;
                        
                        if(debug){
                            char ip_str[INET_ADDRSTRLEN];
                            inet_ntop(AF_INET, &cliaddr.sin_addr, ip_str, INET_ADDRSTRLEN);
                            std::cerr << "[DEBUG] Player '" << pinfo.nickname << "' registered UDP from " 
                                      << ip_str << ":" << ntohs(cliaddr.sin_port) 
                                      << " (" << registered_count << "/" << ROOM_PLAYER_NUM << ")\n";
                        }
                        break;
                    }
                }
                
                if(!found && debug){
                    std::cerr << "[DEBUG] No matching unregistered player for nickname: '" << recv_nickname << "'\n";
                }
            }
        }
    }
    
    if(debug) std::cerr << "[DEBUG] All " << registered_count << " players registered!\n";

    while(game_running && !shutdown_flag){
        // 檢查是否還有玩家
        if(room.player_fds.empty()){
            if(debug) std::cerr << "[DEBUG] No players left, exiting game room\n";
            game_running = false;
            break;
        }
        
        // --- 初始化遊戲 ---
        room.initGame();
        room.startGame();
        
        // --- 初始化並開始遊戲 - 發送 Init Packet ---
        int alive_num = (int)room.player_fds.size();
        int current_rank = alive_num;
        if(debug) std::cerr << "[DEBUG] Sending INIT packets to " << room.player_fds.size() << " players\n";
        
        // 檢查玩家數量
        if(alive_num == 0){
            if(debug) std::cerr << "[DEBUG] No players, exiting game\n";
            game_running = false;
            break;
        }
        
        // 生成初始化封包（只需生成一次，所有玩家收到相同的地圖）
        std::string init_packet = room.serializeInitState();
        
        for(auto &[tcp_fd, pinfo] : room.player_fds){
            pinfo.alive = true;
            pinfo.rank = 0;
            gettimeofday(&pinfo.last_active_time, 0);
            
            if(debug){
                char ip_str[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &pinfo.addr.sin_addr, ip_str, INET_ADDRSTRLEN);
                std::cerr << "[DEBUG] Sending INIT to " << pinfo.nickname << " at " << ip_str << ":" << ntohs(pinfo.addr.sin_port) << "\n";
            }
            send_udp(udpfd, std::string("6 ") + init_packet, pinfo.addr);
        }

        // --- Main Game Loop ---
        if(debug) std::cerr << "[DEBUG] Entering main game loop, alive_num=" << alive_num << "\n";
        while(alive_num > 0){
            // 如果只剩一個或沒有玩家，結束遊戲
            if(alive_num <= 1) break;
            
            int ret = poll(&pfd, 1, GAME_TICK_MS);

            if(ret > 0 && (pfd.revents & POLLIN)){
                len = sizeof(cliaddr);
                ssize_t n = recvfrom(udpfd, buffer, MAXLINE, 0, (struct sockaddr*)&cliaddr, &len);
                if(n > 0){
                    std::string msg(buffer, n);
                    if(debug){
                        char ip_str[INET_ADDRSTRLEN];
                        inet_ntop(AF_INET, &cliaddr.sin_addr, ip_str, INET_ADDRSTRLEN);
                        std::cerr << "[DEBUG] UDP RECV from " << ip_str << ":" << ntohs(cliaddr.sin_port) << " msg=" << msg;
                    }
                    // 用 IP + Port 精確比對玩家
                    int player_tcp_fd = find_player_fd_by_addr(cliaddr);
                    if(player_tcp_fd < 0) continue; // 不是我們的玩家，忽略
                    
                    // 安全地檢查 player_fds 中是否存在此 fd
                    auto player_it = room.player_fds.find(player_tcp_fd);
                    if(player_it == room.player_fds.end()) continue;
                    
                    PlayerInfo *player = &player_it->second;
                    gettimeofday(&player->last_active_time, 0);

                    // 玩家斷線通知 "0\n"
                    if(msg == "0\n" || msg == "0"){
                        if(player->alive){
                            player->alive = false;
                            player->rank = current_rank--;
                            --alive_num;
                            if(debug) std::cerr << "[DEBUG] Player disconnected, alive_num=" << alive_num << "\n";
                            // 將角色標記為死亡（讓他在地圖上消失）
                            Character* c = room.getPlayerCharacter(player_tcp_fd);
                            if(c){
                                // 角色死亡處理（未來可加入掉落道具等）
                            }
                        }
                        continue;
                    }

                    // 處理玩家操作封包（按鍵輸入）
                    // 移除換行符
                    while(!msg.empty() && (msg.back() == '\n' || msg.back() == '\r'))
                        msg.pop_back();
                    
                    if(!msg.empty()){
                        char action = msg[0];
                        // 找到對應的 tcp_fd
                        int action_tcp_fd = -1;
                        for(auto &[fd, pinfo] : room.player_fds){
                            if(pinfo.addr.sin_addr.s_addr == cliaddr.sin_addr.s_addr &&
                               pinfo.addr.sin_port == cliaddr.sin_port){
                                action_tcp_fd = fd;
                                break;
                            }
                        }
                        if(action_tcp_fd >= 0){
                            room.processPlayerAction(action_tcp_fd, action);
                        }
                    }
                }
            }

            // 更新遊戲邏輯（每個 tick 執行一次）
            room.tick();
            
            // 檢查玩家角色是否死亡
            for(auto &[tcp_fd, player] : room.player_fds){
                if(!player.alive) continue;
                Character* c = room.getPlayerCharacter(tcp_fd);
                if(c && c->getLives() <= 0){
                    player.alive = false;
                    player.rank = current_rank--;
                    --alive_num;
                    send_udp(udpfd, "3 " + std::to_string(player.rank) + " " + std::to_string(alive_num) + "\n", player.addr);
                }
            }

            // 檢查玩家 idle timeout (超過 1 分鐘沒有任何操作)
            gettimeofday(&now_time, 0);
            for(auto &[tcp_fd, player] : room.player_fds){
                if(!player.alive)
                    continue;
                if(now_time.tv_sec - player.last_active_time.tv_sec >= IDLE_TIMEOUT){
                    player.alive = false;
                    player.rank = current_rank--;
                    --alive_num;
                    send_udp(udpfd, "3 " + std::to_string(player.rank) + " " + std::to_string(alive_num) + "\n", player.addr);
                    // 將角色標記為死亡
                    Character* c = room.getPlayerCharacter(tcp_fd);
                    if(c){
                        // 角色死亡處理
                    }
                    continue;
                }
            }
            
            // 發送增量更新封包給所有存活玩家
            std::string update_packet = room.serializeIncrementalState();
            for(auto &[tcp_fd, player] : room.player_fds){
                if(!player.alive) continue;
                else if(shutdown_flag) break;
                send_udp(udpfd, std::string("6 ") + update_packet, player.addr);
            }
        }

        // --- Game Over: 找出贏家 ---
        if(alive_num >= 1){
            for(auto &[tcp_fd, player] : room.player_fds){
                if(player.alive){
                    player.rank = 1; // Winner
                    send_udp(udpfd, "4 " + std::to_string(alive_num) + "\n", player.addr);
                    player.alive = false;
                    break;
                }
            }
        }else{
            if(debug) std::cerr << "[DEBUG] No players alive, skipping winner notification\n";
        }
        
        // 檢查是否還有玩家
        if(room.player_fds.empty()){
            if(debug) std::cerr << "[DEBUG] No players left after game over, exiting\n";
            game_running = false;
            break;
        }

        // --- 等待玩家選擇 "再來一局" 或 "返回大廳" ---
        int player_count = (int)room.player_fds.size();
        if(player_count == 0){
            game_running = false;
            break;
        }
        
        std::vector<char> player_play_again(player_count, 0);
        int responded_count = 0, play_again_count = 0;
        gettimeofday(&st_time, 0);

        while(responded_count < player_count){
            gettimeofday(&now_time, 0);
            if(now_time.tv_sec - st_time.tv_sec >= IDLE_TIMEOUT){
                if(debug) std::cerr << "[DEBUG] Play again timeout reached\n";
                break; // Timeout
            }

            int ret = poll(&pfd, 1, 1000);
            if(ret > 0 && (pfd.revents & POLLIN)){
                len = sizeof(cliaddr);
                ssize_t n = recvfrom(udpfd, buffer, MAXLINE, 0, (struct sockaddr*)&cliaddr, &len);
                if(n > 0){
                    std::string msg(buffer, n);
                    // 用 IP + Port 精確比對玩家
                    PlayerInfo *player = find_player_by_addr(cliaddr);
                    if(!player) continue;

                    // 找 player_idx
                    int player_idx = 0;
                    for(auto &[tcp_fd, pinfo] : room.player_fds){
                        if(&pinfo == player) break;
                        ++player_idx;
                    }
                    if(player_idx >= player_count) continue;
                    if(player_play_again[player_idx])
                        continue;

                    // 斷線 "0\n"
                    if(msg == "0\n" || msg == "0"){
                        player_play_again[player_idx] = 2;
                        ++responded_count;
                    }
                    // 再來一局 "1\n"
                    else if(msg == "1\n" || msg == "1"){
                        player_play_again[player_idx] = 1;
                        ++responded_count;
                        ++play_again_count;
                    }
                }
            }
        }
        // 如果不是所有玩家都選擇再來一局，結束遊戲循環
        if(play_again_count != player_count || play_again_count == 0){
            if(debug) std::cerr << "[DEBUG] Not all players want to play again (" << play_again_count << "/" << player_count << "), ending game\n";
            game_running = false;
        }
    }
    if(debug) std::cerr << "[DEBUG] Exiting game loop, closing UDP socket\n";
    close(udpfd);
}

void GameServer::stop(){
    //----------------------------------------------
    // [TODO]: 如果有什麼需要釋放的東西，記得在這裡處理
    //----------------------------------------------
    if(debug) std::cerr << "[DEBUG] stop() called\n";
    
    // Ignore SIGCHLD during cleanup to avoid race conditions
    // We will manually waitpid() for children
    signal(SIGCHLD, SIG_IGN);

    // Close all waiting room clients
    if(debug) std::cerr << "[DEBUG] Closing waiting room clients: " << waiting_room.size() << "\n";
    for(auto& wp : waiting_room){
        if(wp.tcp_fd >= 0){
            send_tcp(wp.tcp_fd, "4\n"); // 通知斷線
            close(wp.tcp_fd);
            wp.tcp_fd = -1;
        }
    }
    waiting_room.clear();
    if(debug) std::cerr << "[DEBUG] waiting_room cleared\n";

    // Close all in-game players' TCP connections
    if(debug) std::cerr << "[DEBUG] Closing in-game players: " << in_game_players.size() << "\n";
    for(auto& igp : in_game_players){
        if(igp.tcp_fd >= 0){
            close(igp.tcp_fd);
            igp.tcp_fd = -1;
        }
    }
    in_game_players.clear();
    if(debug) std::cerr << "[DEBUG] in_game_players cleared\n";

    // Send SIGTERM to all child processes and wait for them
    if(debug) std::cerr << "[DEBUG] Killing child processes: " << game_rooms.size() << "\n";
    for(pid_t pid : game_rooms){
        if(debug) std::cerr << "[DEBUG] Killing pid " << pid << "\n";
        kill(pid, SIGTERM);
    }
    
    // Wait for all children to exit
    if(debug) std::cerr << "[DEBUG] Waiting for children to exit\n";
    while(!game_rooms.empty()){
        pid_t pid = waitpid(-1, nullptr, WNOHANG);
        if(pid > 0){
            if(debug) std::cerr << "[DEBUG] Child " << pid << " exited\n";
            game_rooms.erase(pid);
        }else if(pid == 0){
            // No child ready yet, wait a bit
            usleep(10000); // 10ms
        }else{
            // ECHILD: no more children, clear the map and break
            if(debug) std::cerr << "[DEBUG] waitpid returned " << pid << ", errno=" << errno << " (no more children)\n";
            break;
        }
    }
    game_rooms.clear();
    if(debug) std::cerr << "[DEBUG] game_rooms cleared\n";
    std::cerr.flush();

    if(listenfd >= 0){
        close(listenfd);
        listenfd = -1;
    }
    if(debug) std::cerr << "[DEBUG] listenfd closed\n";
    std::cerr.flush();
    std::cout << "Server stopped.\n";
    std::cout.flush();
    if(debug) std::cerr << "[DEBUG] stop() finished\n";
    std::cerr.flush();
}