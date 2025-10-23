#include "game_state.h"
#include "protocol.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <map>
#include <cstring>
#include <poll.h>
#include <vector>

class GameServer {
private:
    int server_socket;
    std::map<int, int> client_to_player;  // socket fd -> player id
    GameState game_state;
    bool running;
    
public:
    GameServer() : server_socket(-1), running(false) {}
    
    ~GameServer() {
        if (server_socket >= 0) {
            close(server_socket);
        }
    }
    
    bool initialize(int port) {
        server_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket < 0) {
            std::cerr << "Failed to create socket" << std::endl;
            return false;
        }
        
        int opt = 1;
        setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);
        
        if (bind(server_socket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            std::cerr << "Failed to bind socket" << std::endl;
            close(server_socket);
            return false;
        }
        
        if (listen(server_socket, MAX_PLAYERS) < 0) {
            std::cerr << "Failed to listen" << std::endl;
            close(server_socket);
            return false;
        }
        
        // Set non-blocking
        fcntl(server_socket, F_SETFL, O_NONBLOCK);
        
        game_state.initialize();
        running = true;
        
        std::cout << "Server initialized on port " << port << std::endl;
        return true;
    }
    
    void run() {
        std::vector<struct pollfd> poll_fds;
        
        while (running) {
            poll_fds.clear();
            
            // Add server socket
            struct pollfd server_pfd;
            server_pfd.fd = server_socket;
            server_pfd.events = POLLIN;
            poll_fds.push_back(server_pfd);
            
            // Add client sockets
            for (const auto& pair : client_to_player) {
                struct pollfd client_pfd;
                client_pfd.fd = pair.first;
                client_pfd.events = POLLIN;
                poll_fds.push_back(client_pfd);
            }
            
            // Poll with timeout
            int ret = poll(poll_fds.data(), poll_fds.size(), 100);
            
            if (ret > 0) {
                // Check server socket for new connections
                if (poll_fds[0].revents & POLLIN) {
                    acceptNewClient();
                }
                
                // Check client sockets
                for (size_t i = 1; i < poll_fds.size(); i++) {
                    if (poll_fds[i].revents & POLLIN) {
                        handleClientMessage(poll_fds[i].fd);
                    }
                }
            }
            
            // Update game state
            game_state.update();
            
            // Broadcast game state to all clients
            broadcastGameState();
            
            // Small delay
            usleep(16666);  // ~60 FPS
        }
    }
    
    void stop() {
        running = false;
    }
    
private:
    void acceptNewClient() {
        struct sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);
        int client_fd = accept(server_socket, (struct sockaddr*)&client_addr, &addr_len);
        
        if (client_fd < 0) return;
        
        fcntl(client_fd, F_SETFL, O_NONBLOCK);
        
        std::cout << "New client connected: " << client_fd << std::endl;
        
        // Wait for connect message to assign player
        client_to_player[client_fd] = -1;  // Not yet assigned
    }
    
    void handleClientMessage(int client_fd) {
        char buffer[BUFFER_SIZE];
        int bytes_read = recv(client_fd, buffer, sizeof(buffer), 0);
        
        if (bytes_read <= 0) {
            // Client disconnected
            removeClient(client_fd);
            return;
        }
        
        MessageHeader* header = (MessageHeader*)buffer;
        
        switch (header->type) {
            case MSG_CONNECT: {
                ConnectMessage* msg = (ConnectMessage*)buffer;
                std::string name(msg->player_name);
                int player_id = game_state.addPlayer(name);
                
                if (player_id >= 0) {
                    client_to_player[client_fd] = player_id;
                    std::cout << "Player " << name << " joined (ID: " << player_id << ")" << std::endl;
                    
                    // Send game start if ready
                    if (game_state.isGameStarted()) {
                        MessageHeader start_msg;
                        start_msg.type = MSG_GAME_START;
                        start_msg.length = sizeof(MessageHeader);
                        broadcastToAll((char*)&start_msg, sizeof(start_msg));
                    }
                } else {
                    close(client_fd);
                    client_to_player.erase(client_fd);
                }
                break;
            }
            
            case MSG_MOVE: {
                MoveMessage* msg = (MoveMessage*)buffer;
                int player_id = client_to_player[client_fd];
                if (player_id >= 0) {
                    game_state.movePlayer(player_id, msg->direction);
                }
                break;
            }
            
            case MSG_SELECT_ITEM: {
                SelectItemMessage* msg = (SelectItemMessage*)buffer;
                int player_id = client_to_player[client_fd];
                if (player_id >= 0) {
                    game_state.selectItem(player_id, msg->delta);
                }
                break;
            }
            
            case MSG_USE_ITEM: {
                int player_id = client_to_player[client_fd];
                if (player_id >= 0) {
                    game_state.useItem(player_id);
                }
                break;
            }
            
            case MSG_DROP_ITEM: {
                int player_id = client_to_player[client_fd];
                if (player_id >= 0) {
                    game_state.dropItem(player_id);
                }
                break;
            }
        }
    }
    
    void removeClient(int client_fd) {
        auto it = client_to_player.find(client_fd);
        if (it != client_to_player.end()) {
            if (it->second >= 0) {
                game_state.removePlayer(it->second);
                std::cout << "Player " << it->second << " disconnected" << std::endl;
            }
            client_to_player.erase(it);
        }
        close(client_fd);
    }
    
    void broadcastGameState() {
        char buffer[BUFFER_SIZE];
        GameStateMessage* msg = (GameStateMessage*)buffer;
        msg->header.type = MSG_GAME_STATE;
        
        game_state.serializeState(*msg);
        
        msg->header.length = sizeof(MessageHeader) + sizeof(uint8_t) + 
                            msg->player_count * sizeof(PlayerState) + sizeof(uint8_t);
        
        broadcastToAll(buffer, msg->header.length);
        
        // Check if game ended
        if (game_state.isGameEnded()) {
            MessageHeader end_msg;
            end_msg.type = MSG_GAME_END;
            end_msg.length = sizeof(MessageHeader);
            broadcastToAll((char*)&end_msg, sizeof(end_msg));
            
            std::cout << "Game ended. Winner: Player " << game_state.getWinnerId() << std::endl;
        }
    }
    
    void broadcastToAll(const char* data, size_t len) {
        for (const auto& pair : client_to_player) {
            if (pair.second >= 0) {  // Only send to connected players
                send(pair.first, data, len, 0);
            }
        }
    }
};

int main(int argc, char* argv[]) {
    int port = DEFAULT_PORT;
    
    if (argc > 1) {
        port = atoi(argv[1]);
    }
    
    GameServer server;
    if (!server.initialize(port)) {
        return 1;
    }
    
    std::cout << "Maze Fighter Server" << std::endl;
    std::cout << "Waiting for " << MAX_PLAYERS << " players..." << std::endl;
    
    server.run();
    
    return 0;
}
