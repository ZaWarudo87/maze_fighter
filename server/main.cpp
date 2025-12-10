#include <csignal>
#include <iostream>

#include "GameServer.h"

int main(){
    GameServer server;
    if(signal(SIGINT, SocketWrap::sig_int) == SIG_ERR){
        std::cerr << "Failed to set signal handler for SIGINT.\n";
        exit(1);
    }
    server.build_tcp();
    return 0;
}