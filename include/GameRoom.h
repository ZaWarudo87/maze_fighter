#ifndef GAMEROOM_H
#define GAMEROOM_H

#include <map>
#include <utility>
#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>

class GameRoom{
public:
    std::map<int, std::pair<struct sockaddr_in, timeval> > player_fds; // {tcp: {udp, last_active_time}}

    GameRoom() {}
    ~GameRoom() {}

    void add_player(int, struct sockaddr_in);
    void remove_player(int);
};

#endif