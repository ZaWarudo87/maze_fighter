#ifndef GAMEROOM_H
#define GAMEROOM_H

#include <map>
#include <string>
#include <utility>
#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>

struct PlayerInfo{
    struct sockaddr_in addr;
    std::string nickname;
    timeval last_active_time;
    bool alive;
    int rank;
};

class GameRoom{
public:
    std::map<int, PlayerInfo> player_fds; // {tcp_fd: PlayerInfo}

    GameRoom() {}
    ~GameRoom() {}

    void add_player(int, struct sockaddr_in, std::string);
    void remove_player(int);
};

#endif