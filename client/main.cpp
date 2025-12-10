#include <cstdlib>
#include <csignal>
#include <iostream>

#include "GameClient.h"

int main(int argc, char *argv[]){
    std::string server_ip = "127.0.0.1";
    int tcp_port = 8080;
    std::string nickname = "nickname";

    if(argc >= 2)
        server_ip = argv[1];
    if(argc >= 3)
        tcp_port = std::stoi(argv[2]);
    if(argc >= 4)
        nickname = argv[3];

    GameClient client(server_ip, tcp_port, nickname);
    if(signal(SIGINT, SocketWrap::sig_int) == SIG_ERR){
        std::cerr << "Failed to set signal handler for SIGINT.\n";
        exit(1);
    }
    client.connect_tcp();
    return 0;
}