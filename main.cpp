#include "Game.h"
#include <thread>
#include <chrono>

int main() {
    Game game;
    game.init();
    game.gameLoop();
    return 0;
}
