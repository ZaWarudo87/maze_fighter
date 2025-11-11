#include <iostream>
#include <poll.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

#include "GameServer.h"
#include "SignalWrap.h"

void GameServer::sig_chld(int signo){
    pid_t pid;
    int stat;
    while((pid = waitpid(-1, &stat, WNOHANG)) > 0){
        if(WIFEXITED(stat)){
            struct pollfd player_tcp_fds[ROOM_PLAYER_NUM];
            int h = 0;
            for(const auto& [tcp_fd, udp_info] : game_rooms[pid].player_fds){
                player_tcp_fds[h].fd = tcp_fd;
                player_tcp_fds[h].events = POLLIN;
                player_tcp_fds[h].revents = 0;
                send_tcp(tcp_fd, "3\n"); // Ask for queueing next round
                ++h;
            }
            timeval st_time, now_time;
            gettimeofday(&st_time, 0);
            gettimeofday(&now_time, 0);
            
            while(!game_rooms[pid].player_fds.empty() && (now_time.tv_sec - st_time.tv_sec) < 60){
                int poll_count = poll(player_tcp_fds, h, -1);
                if(poll_count < 0){
                    if(errno == EINTR)
                        continue;
                    else{
                        std::cerr << "Poll error.\n";
                        break;
                    }
                }
                for(int i = 0; i < h; ++i){
                    if(player_tcp_fds[i].fd == -1)
                        continue;
                    if(player_tcp_fds[i].revents & POLLIN){
                        std::string msg = recv_tcp(player_tcp_fds[i].fd);
                        if(msg.empty() || msg != "1\n"){
                            close(player_tcp_fds[i].fd);
                            player_tcp_fds[i].fd = -1;
                        }else // Player wants to queue next round
                            client_queue.push(std::make_pair(player_tcp_fds[i].fd, game_rooms[pid].player_fds[player_tcp_fds[i].fd].first));
                        game_rooms[pid].remove_player(player_tcp_fds[i].fd);
                        player_tcp_fds[i].revents = 0;
                    }
                }
                gettimeofday(&now_time, 0);
            }

            std::cout << "Child " << pid << " terminated with exit status " << WEXITSTATUS(stat) << "\n";
        }else{
            std::cout << "Child " << pid << " terminated abnormally\n";
        }
    }
}

void GameServer::send_tcp(int sockfd, std::string message){
    if(writen(sockfd, message.c_str(), message.size()) < 0)
        std::cerr << "Failed to send TCP message: " << message << '\n';
}

void GameServer::send_udp(int sockfd, std::string message, struct sockaddr_in cliaddr){
    if(sendto(sockfd, message.c_str(), message.size(), 0, (struct sockaddr*)&cliaddr, sizeof(cliaddr)) < 0)
        std::cerr << "Failed to send UDP message: " << message << '\n';
}

std::string GameServer::recv_tcp(int sockfd){
    char buffer[MAXLINE];
    ssize_t n = readn(sockfd, buffer, MAXLINE);
    if(n < 0){
        std::cerr << "Failed to receive TCP message.\n";
        return "";
    }
    return std::string(buffer, n);
}

std::string GameServer::recv_udp(int sockfd, struct sockaddr_in cliaddr){
    char buffer[MAXLINE];
    socklen_t len = sizeof(cliaddr);
    ssize_t n = recvfrom(sockfd, buffer, MAXLINE, 0, (struct sockaddr*)&cliaddr, &len);
    if(n < 0){
        std::cerr << "Failed to receive UDP message.\n";
        return "";
    }
    return std::string(buffer, n);
}

GameServer::~GameServer(){
    stop();
}

void GameServer::build_tcp(){
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if(listenfd < 0){
        std::cerr << "Failed to create TCP socket.\n";
        exit(1);
    }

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

    while(true){
        clilen = sizeof(cliaddr);
        if((connfd = accept(listenfd, (struct sockaddr*)&cliaddr, &clilen)) < 0){
            if(errno == EINTR)
                continue;
            else{
                std::cerr << "Failed to accept connection.\n";
                continue;
            }
        }
        client_queue.push(std::make_pair(connfd, cliaddr));
        send_tcp(connfd, "1\n"); // Acknowledge connection

        if(client_queue.size() >= ROOM_PLAYER_NUM){
            GameRoom room();
            struct pollfd player_tcp_fds[ROOM_PLAYER_NUM];
            for(int i = 0; i < ROOM_PLAYER_NUM; ++i){
                room.add_player(client_queue.front().first, client_queue.front().second);
                player_tcp_fds[i].fd = client_queue.front().first;
                player_tcp_fds[i].events = POLLIN;
                player_tcp_fds[i].revents = 0;
                client_queue.pop();
            }

            pid_t childpid = fork();
            if(childpid < 0){
                std::cerr << "Fork error.\n";
                for(const auto& [tcp_fd, udp_info] : room.player_fds){
                    // send_tcp(tcp_fd, "0\n");
                    client_queue.push(std::make_pair(tcp_fd, udp_info.first));
                }
                continue;
            }else if(childpid == 0){
                close(listenfd);
                int udp_port = port + 10 + udp_port_num;
                udp_port_num = (udp_port_num + 1) % max_room_id;
                for(const auto& [tcp_fd, udp_info] : room.player_fds){
                    send_tcp(tcp_fd, "2 " + std::to_string(udp_port) + "\n"); // [state] [port]\n
                    close(tcp_fd);
                }
                build_udp(udp_port, room);
                exit(0);
            }else
                game_rooms[childpid] = room;
        }
    }
}

void GameServer::build_udp(int udp_port, GameRoom& room){ // not finished
    int udpfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(udpfd < 0){
        std::cerr << "Failed to create UDP socket.\n";
        return;
    }

    struct sockaddr_in udp_servaddr;
    bzero(&udp_servaddr, sizeof(udp_servaddr));
    udp_servaddr.sin_family = AF_INET;
    udp_servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    udp_servaddr.sin_port = htons(udp_port);

    if(bind(udpfd, (struct sockaddr*)&udp_servaddr, sizeof(udp_servaddr)) < 0){
        std::cerr << "Failed to bind UDP socket.\n";
        close(udpfd);
        return;
    }

    // Game logic using UDP would go here

    close(udpfd);
}

void GameServer::stop(){
    if(listenfd >= 0){
        close(listenfd);
        listenfd = -1;
    }
}