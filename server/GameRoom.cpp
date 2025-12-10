#include "GameRoom.h"

void GameRoom::add_player(int tcp_fd, struct sockaddr_in addr, std::string nickname){
    timeval current_time;
    gettimeofday(&current_time, 0);
    PlayerInfo info;
    info.addr = addr;
    info.nickname = nickname;
    info.last_active_time = current_time;
    info.alive = true;
    info.rank = 0;
    player_fds[tcp_fd] = info;
}

void GameRoom::remove_player(int tcp_fd){
    player_fds.erase(tcp_fd);
}