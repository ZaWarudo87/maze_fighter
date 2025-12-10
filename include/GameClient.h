#ifndef GAMECLIENT_H
#define GAMECLIENT_H

#include <termios.h>
#include <unistd.h>

#include "SocketWrap.h"

class GameClient : public SocketWrap{
private:
    int sockfd, tcp_port, udp_port;
    struct sockaddr_in tcp_servaddr, udp_servaddr;
    std::string nickname, server_ip;
    static struct termios oldt;
    static volatile sig_atomic_t shutdown_flag;

    static void restore_terminal();
    void set_terminal();

public:
    GameClient(std::string s = "127.0.0.1", int p = PORT, std::string n = "nickname", bool d = 0, bool sd = 0):
        server_ip(s), tcp_port(p), nickname(n) {
            SocketWrap::shutdown_flag = &shutdown_flag;
            debug = d;
            so_debug = sd;
        }
    ~GameClient() { disconnect(); }

    void connect_tcp();
    void connect_udp();
    void disconnect();
};

#endif