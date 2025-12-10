#include <arpa/inet.h>
#include <cerrno>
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
                        std::cout << "\033[2J\033[H"; // Clear screen
                        //---------------------------------------------------
                        // [TODO]: 在這裡進行地圖渲染，地圖資料是 msg.substr(2)
                        
                        //---------------------------------------------------
                        // std::cout << msg.substr(2);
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
                        case 'q': case 'Q':
                            send_udp(udpfd, "0\n", udp_servaddr);
                            send_tcp(sockfd, "2\n");
                            // fcntl(STDIN_FILENO, F_SETFL, flags);
                            restore_terminal();
                            close(udpfd);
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
    // [TODO]: 如果有什麼需要釋放的東西，記得在這裡處理
    //----------------------------------------------

    if(!shutdown_flag){
        shutdown_flag = 1;
        send_tcp(sockfd, "0\n"); // Notify server about disconnection
        close(sockfd);
    }
}