#include <csignal>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>

#define MAXLINE 4096
#define PORT 8080
#define ROOM_PLAYER_NUM 4
#define MAX_ROOM_NUM 16

class SocketWrap{
public:
    static void sig_int(int);
    
protected:
    bool debug, so_debug;
    static volatile sig_atomic_t *shutdown_flag;

    void send_tcp(int, std::string);
    void send_udp(int, std::string, struct sockaddr_in);
    std::string recv_tcp(int);
    std::string recv_udp(int, struct sockaddr_in);
};