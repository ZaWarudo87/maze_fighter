#include "protocol.h"
#include "game_constants.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <iostream>
#include <cstring>
#include <locale>
#include <wchar.h>

class GameClient {
private:
    int socket_fd;
    bool running;
    bool game_started;
    int my_player_id;
    PlayerState players[MAX_PLAYERS];
    uint8_t player_count;
    char map_data[MAP_HEIGHT][MAP_WIDTH];
    struct termios old_terminal;
    
public:
    GameClient() : socket_fd(-1), running(false), game_started(false), 
                   my_player_id(-1), player_count(0) {
        memset(map_data, TILE_EMPTY, sizeof(map_data));
    }
    
    ~GameClient() {
        if (socket_fd >= 0) {
            close(socket_fd);
        }
        restoreTerminal();
    }
    
    bool connect(const char* host, int port, const std::string& player_name) {
        socket_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (socket_fd < 0) {
            std::cerr << "Failed to create socket" << std::endl;
            return false;
        }
        
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        
        if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
            std::cerr << "Invalid address" << std::endl;
            close(socket_fd);
            return false;
        }
        
        if (::connect(socket_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            std::cerr << "Connection failed" << std::endl;
            close(socket_fd);
            return false;
        }
        
        fcntl(socket_fd, F_SETFL, O_NONBLOCK);
        
        // Send connect message
        ConnectMessage msg;
        msg.header.type = MSG_CONNECT;
        msg.header.length = sizeof(ConnectMessage);
        strncpy(msg.player_name, player_name.c_str(), sizeof(msg.player_name) - 1);
        msg.player_name[sizeof(msg.player_name) - 1] = '\0';
        
        send(socket_fd, &msg, sizeof(msg), 0);
        
        setupTerminal();
        running = true;
        
        std::cout << "Connected to server" << std::endl;
        return true;
    }
    
    void run() {
        while (running) {
            handleInput();
            receiveMessages();
            render();
            usleep(16666);  // ~60 FPS
        }
    }
    
private:
    void setupTerminal() {
        struct termios new_terminal;
        tcgetattr(STDIN_FILENO, &old_terminal);
        new_terminal = old_terminal;
        new_terminal.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &new_terminal);
        fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);
        
        // Set UTF-8 locale for wide characters
        setlocale(LC_ALL, "");
    }
    
    void restoreTerminal() {
        tcsetattr(STDIN_FILENO, TCSANOW, &old_terminal);
    }
    
    void handleInput() {
        char ch;
        if (read(STDIN_FILENO, &ch, 1) > 0) {
            // Handle arrow keys (ESC sequences)
            if (ch == 27) {  // ESC
                char seq[2];
                if (read(STDIN_FILENO, &seq[0], 1) > 0) {
                    if (seq[0] == '[') {
                        if (read(STDIN_FILENO, &seq[1], 1) > 0) {
                            if (seq[1] == 'A') {  // Up arrow
                                MoveMessage msg;
                                msg.header.type = MSG_MOVE;
                                msg.header.length = sizeof(MoveMessage);
                                msg.direction = DIR_UP;
                                send(socket_fd, &msg, sizeof(msg), 0);
                                return;
                            } else if (seq[1] == 'B') {  // Down arrow
                                MoveMessage msg;
                                msg.header.type = MSG_MOVE;
                                msg.header.length = sizeof(MoveMessage);
                                msg.direction = DIR_DOWN;
                                send(socket_fd, &msg, sizeof(msg), 0);
                                return;
                            } else if (seq[1] == 'C') {  // Right arrow
                                MoveMessage msg;
                                msg.header.type = MSG_MOVE;
                                msg.header.length = sizeof(MoveMessage);
                                msg.direction = DIR_RIGHT;
                                send(socket_fd, &msg, sizeof(msg), 0);
                                return;
                            } else if (seq[1] == 'D') {  // Left arrow
                                MoveMessage msg;
                                msg.header.type = MSG_MOVE;
                                msg.header.length = sizeof(MoveMessage);
                                msg.direction = DIR_LEFT;
                                send(socket_fd, &msg, sizeof(msg), 0);
                                return;
                            }
                        }
                    }
                }
                running = false;  // ESC without arrow = quit
                return;
            }
            
            switch (ch) {
                case 's':
                case 'S':
                {
                    // S is for drop item
                    DropItemMessage msg;
                    msg.header.type = MSG_DROP_ITEM;
                    msg.header.length = sizeof(DropItemMessage);
                    send(socket_fd, &msg, sizeof(msg), 0);
                    break;
                }
                case 'a':
                case 'A':
                {
                    // A key for selecting previous item
                    SelectItemMessage msg;
                    msg.header.type = MSG_SELECT_ITEM;
                    msg.header.length = sizeof(SelectItemMessage);
                    msg.delta = -1;
                    send(socket_fd, &msg, sizeof(msg), 0);
                    break;
                }
                case 'd':
                case 'D':
                {
                    // D key for selecting next item
                    SelectItemMessage msg;
                    msg.header.type = MSG_SELECT_ITEM;
                    msg.header.length = sizeof(SelectItemMessage);
                    msg.delta = 1;
                    send(socket_fd, &msg, sizeof(msg), 0);
                    break;
                }
                case ' ':
                {
                    UseItemMessage msg;
                    msg.header.type = MSG_USE_ITEM;
                    msg.header.length = sizeof(UseItemMessage);
                    send(socket_fd, &msg, sizeof(msg), 0);
                    break;
                }
                case 'q':
                case 'Q':
                    running = false;
                    break;
            }
        }
    }
    
    void receiveMessages() {
        char buffer[BUFFER_SIZE];
        int bytes_read = recv(socket_fd, buffer, sizeof(buffer), 0);
        
        if (bytes_read > 0) {
            MessageHeader* header = (MessageHeader*)buffer;
            
            switch (header->type) {
                case MSG_GAME_STATE: {
                    GameStateMessage* msg = (GameStateMessage*)buffer;
                    player_count = msg->player_count;
                    for (int i = 0; i < player_count; i++) {
                        players[i] = msg->players[i];
                    }
                    break;
                }
                
                case MSG_GAME_START:
                    game_started = true;
                    std::cout << "\nGame Started!" << std::endl;
                    break;
                
                case MSG_GAME_END:
                    std::cout << "\nGame Ended!" << std::endl;
                    running = false;
                    break;
            }
        }
    }
    
    void render() {
        // Clear screen
        std::cout << "\033[2J\033[H";
        
        if (!game_started) {
            std::cout << "Waiting for players... (" << (int)player_count << "/" << MAX_PLAYERS << ")" << std::endl;
            return;
        }
        
        // Create display map
        char display[MAP_HEIGHT][MAP_WIDTH];
        for (int y = 0; y < MAP_HEIGHT; y++) {
            for (int x = 0; x < MAP_WIDTH; x++) {
                display[y][x] = TILE_EMPTY;
            }
        }
        
        // Draw players
        for (int i = 0; i < player_count; i++) {
            int x = players[i].x;
            int y = players[i].y;
            if (x >= 0 && x < MAP_WIDTH && y >= 0 && y < MAP_HEIGHT) {
                char symbol = '1' + i;
                if (players[i].state == PLAYER_DEAD) {
                    symbol = 'X';
                } else if (players[i].state == PLAYER_STUNNED) {
                    symbol = 'Z';
                }
                display[y][x] = symbol;
            }
        }
        
        // Draw map with wide characters for better display
        std::cout << "┏";
        for (int x = 0; x < MAP_WIDTH; x++) std::cout << "━";
        std::cout << "┓" << std::endl;
        
        for (int y = 0; y < MAP_HEIGHT; y++) {
            std::cout << "┃";
            for (int x = 0; x < MAP_WIDTH; x++) {
                char tile = display[y][x];
                if (tile == TILE_EMPTY) {
                    std::cout << " ";
                } else {
                    std::cout << tile;
                }
            }
            std::cout << "┃" << std::endl;
        }
        
        std::cout << "┗";
        for (int x = 0; x < MAP_WIDTH; x++) std::cout << "━";
        std::cout << "┛" << std::endl;
        
        // Display player info
        for (int i = 0; i < player_count; i++) {
            std::cout << "Player " << (i + 1) << ": ";
            std::cout << "Gems: " << (int)players[i].gems_collected << "/" << GEMS_TO_WIN << " | ";
            std::cout << "Inventory: [";
            for (int j = 0; j < INVENTORY_SIZE; j++) {
                if (j == players[i].selected_slot) std::cout << "*";
                switch (players[i].inventory[j]) {
                    case ITEM_BOMB: std::cout << "B"; break;
                    case ITEM_DART: std::cout << "D"; break;
                    default: std::cout << "-"; break;
                }
                if (j == players[i].selected_slot) std::cout << "*";
                std::cout << " ";
            }
            std::cout << "] | ";
            
            switch (players[i].state) {
                case PLAYER_ALIVE: std::cout << "ALIVE"; break;
                case PLAYER_DEAD: std::cout << "DEAD"; break;
                case PLAYER_STUNNED: std::cout << "STUNNED"; break;
            }
            std::cout << std::endl;
        }
        
        std::cout << "\nControls: WASD=Move/Select, Space=Use Item, S=Drop, Q=Quit" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    std::string host = "127.0.0.1";
    int port = DEFAULT_PORT;
    std::string player_name;
    
    if (argc > 1) {
        host = argv[1];
    }
    if (argc > 2) {
        port = atoi(argv[2]);
    }
    if (argc > 3) {
        player_name = argv[3];
    } else {
        std::cout << "Enter your name: ";
        std::getline(std::cin, player_name);
    }
    
    GameClient client;
    if (!client.connect(host.c_str(), port, player_name)) {
        return 1;
    }
    
    std::cout << "Maze Fighter Client" << std::endl;
    std::cout << "Connecting to " << host << ":" << port << std::endl;
    
    client.run();
    
    return 0;
}
