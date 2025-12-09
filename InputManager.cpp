#include "include/InputManager.h"
#include <iostream>

#ifndef _WIN32
static struct termios orig_termios;
static int orig_flags = 0;
static bool im_initialized = false;

bool InputManager::init() {
    if (im_initialized) return true;
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) return false;
    struct termios newt = orig_termios;
    newt.c_lflag &= ~(ICANON | ECHO);
    newt.c_cc[VMIN] = 0;
    newt.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &newt) == -1) return false;
    orig_flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    if (orig_flags == -1) {
        // attempt to restore
        tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
        return false;
    }
    if (fcntl(STDIN_FILENO, F_SETFL, orig_flags | O_NONBLOCK) == -1) {
        tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
        return false;
    }
    im_initialized = true;
    return true;
}

void InputManager::restore() {
    if (!im_initialized) return;
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
    fcntl(STDIN_FILENO, F_SETFL, orig_flags);
    im_initialized = false;
}

bool InputManager::keyPressed(){
    fd_set readfds;
    struct timeval tv;
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);
    tv.tv_sec = 0; tv.tv_usec = 0;
    int rv = select(STDIN_FILENO + 1, &readfds, NULL, NULL, &tv);
    return (rv > 0) && FD_ISSET(STDIN_FILENO, &readfds);
}

char InputManager::getKey() {
    char buf[8];
    ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
    if (n <= 0) return '\0';
    // If first byte is ESC (27), may be an arrow sequence
    if (buf[0] == 27 && n >= 3 && buf[1] == '[') {
        char code = buf[2];
        switch (code) {
            case 'A': return 'w'; // up
            case 'B': return 's'; // down
            case 'C': return 'd'; // right
            case 'D': return 'a'; // left
            default: return '\0';
        }
    }
    return buf[0];
}

int InputManager::classifyKey(char key) {
    switch (key) {
        case 27: return 0; // ESC
        case 'w': case 'W': 
        case 'a': case 'A': 
        case 's': case 'S': 
        case 'd': case 'D': return 1; // movement keys
        case '1': case '2': case '3': case '4': 
        case '5': return 2; // selection
        case ' ': case 'F': case 'f': return 3; // item
        
        default: return '\0';
    }
}

#else
// Windows stub implementations
bool InputManager::init() { return true; }
void InputManager::restore() {}
static bool InputManager::keyPressed() { return _kbhit(); }
char InputManager::getKey() {
     if (_kbhit()) return static_cast<char>(_getch());
        return '\0';
}
#endif

