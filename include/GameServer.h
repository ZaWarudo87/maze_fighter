#ifndef GAMESERVER_H
#define GAMESERVER_H

#include <vector>
#include <set>

#include "GameRoom.h"
#include "SocketWrap.h"

struct WaitingPlayer{
    int tcp_fd;
    struct sockaddr_in addr;
    std::string nickname;
    bool confirmed;
};

// 在遊戲中的玩家 (parent 保留 tcp_fd 以便處理返回大廳)
struct InGamePlayer{
    int tcp_fd;
    struct sockaddr_in addr;
    std::string nickname;
};

class GameServer : public SocketWrap{
private:
    int listenfd, connfd, port, so_rcvbuf_tcp, so_sndbuf_tcp, so_rcvbuf_udp, so_sndbuf_udp;
    int ip_ttl, backlog, udp_port_num, max_room_id;
    socklen_t clilen;
    struct sockaddr_in cliaddr, servaddr;
    std::vector<WaitingPlayer> waiting_room;
    std::vector<InGamePlayer> in_game_players; // 追蹤正在遊戲中的玩家
    static std::set<pid_t> game_rooms;  // Just track child PIDs, no GameRoom storage
    static volatile sig_atomic_t shutdown_flag;

    static void sig_chld(int);

public:
    GameServer(int p = PORT, int b = 64, bool d = 0, bool sd = 0, int it = 64):
        port(p), backlog(b), ip_ttl(it), udp_port_num(0), max_room_id(MAX_ROOM_NUM * 2) {
            SocketWrap::shutdown_flag = &shutdown_flag;
            debug = d;
            so_debug = sd;
        }
    ~GameServer() { stop(); }

    void build_tcp();
    void build_udp(int, GameRoom&);
    void stop();
};

#endif