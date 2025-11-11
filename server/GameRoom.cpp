#include "GameRoom.h"

void GameRoom::add_player(int tcp_fd, struct sockaddr_in udp_addr){
    timeval current_time;
    gettimeofday(&current_time, 0);
    player_fds[tcp_fd] = std::make_pair(udp_addr, current_time);
}

void GameRoom::remove_player(int tcp_fd){
    player_fds.erase(tcp_fd);
}