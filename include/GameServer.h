#ifndef GAMESERVER_H
#define GAMESERVER_H

#include <queue>
#include <string>

#include "GameRoom.h"

#define PORT 8080
#define MAXLINE 1024
#define ROOM_PLAYER_NUM 4
#define MAX_ROOM_NUM 16

class GameServer{
private:
    int listenfd, connfd, port, so_rcvbuf_tcp, so_sndbuf_tcp, so_rcvbuf_udp, so_sndbuf_udp;
    int ip_ttl, backlog, udp_port_num, max_room_id;
    socklen_t clilen;
    struct sockaddr_in cliaddr, servaddr;
    bool debug, so_debug;
    std::queue<std::pair<int, struct sockaddr_in> > client_queue;
    std::map<pid_t, GameRoom> game_rooms;

    void sig_chld(int);
    void send_tcp(int, std::string);
    void send_udp(int, std::string, struct sockaddr_in);
    std::string recv_tcp(int);
    std::string recv_udp(int, struct sockaddr_in);

public:
    GameServer(int p = PORT, int b = 64, bool d = 0, bool sd = 0, int it = 64):
        port(p), backlog(b), debug(d), so_debug(sd), ip_ttl(it), udp_port_num(0), 
        max_room_id(MAX_ROOM_NUM * 2) {}
    ~GameServer();

    void build_tcp();
    void build_udp(int, GameRoom&);
    void stop();
};

#endif