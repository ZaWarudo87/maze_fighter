#include <arpa/inet.h>
#include <iostream>
#include <unistd.h>

#include "SocketWrap.h"

volatile sig_atomic_t* SocketWrap::shutdown_flag = 0;

void SocketWrap::sig_int(int signo){
    // Note: Only use async-signal-safe functions in signal handlers!
    // write() is async-signal-safe, std::cout is NOT.
    const char msg[] = "\nReceived SIGINT, shutting down...\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    *shutdown_flag = 1;
}

void SocketWrap::send_tcp(int sockfd, std::string message){
    ssize_t n = write(sockfd, message.c_str(), message.size());
    if(n < 0) 
        std::cerr << "Failed to send TCP message: " << message << '\n';
    else if(debug)
        std::cerr << "[DEBUG] TCP SEND fd=" << sockfd << " len=" << n << " msg=" << message;
}

void SocketWrap::send_udp(int sockfd, std::string message, struct sockaddr_in cliaddr){
    ssize_t n = sendto(sockfd, message.c_str(), message.size(), 0, (struct sockaddr*)&cliaddr, sizeof(cliaddr));
    if(n < 0)
        std::cerr << "Failed to send UDP message: " << message << " errno=" << errno << '\n';
    else if(debug){
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &cliaddr.sin_addr, ip_str, INET_ADDRSTRLEN);
        std::cerr << "[DEBUG] UDP SEND to " << ip_str << ":" << ntohs(cliaddr.sin_port) 
                  << " len=" << n << " msg=" << message;
    }
}

std::string SocketWrap::recv_tcp(int sockfd){
    char buffer[MAXLINE];
    ssize_t n = read(sockfd, buffer, MAXLINE); 
    if(n < 0){
        std::cerr << "Failed to receive TCP message.\n";
        return "";
    }
    std::string msg(buffer, n);
    if(debug)
        std::cerr << "[DEBUG] TCP RECV fd=" << sockfd << " len=" << n << " msg=" << msg;
    return msg;
}

std::string SocketWrap::recv_udp(int sockfd, struct sockaddr_in cliaddr){
    char buffer[MAXLINE];
    socklen_t len = sizeof(cliaddr);
    ssize_t n = recvfrom(sockfd, buffer, MAXLINE, 0, (struct sockaddr*)&cliaddr, &len);
    if(n < 0){
        std::cerr << "Failed to receive UDP message.\n";
        return "";
    }
    std::string msg(buffer, n);
    if(debug){
        char ip_str[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &cliaddr.sin_addr, ip_str, INET_ADDRSTRLEN);
        std::cerr << "[DEBUG] UDP RECV from " << ip_str << ":" << ntohs(cliaddr.sin_port) 
                  << " len=" << n << " msg=" << msg;
    }
    return msg;
}
