#include "Game.h"
#include <termios.h>

using namespace std;

Game::Game() : running(true), map() {
    // 初始化玩家和 NPC
    participants.push_back(make_shared<Player>(1, 1));
    participants.push_back(make_shared<Bot>(18, 13));
    participants.push_back(make_shared<Bot>(1, 13));
    participants.push_back(make_shared<Bot>(18, 1));
}

void init();
void Game::gameLoop(){
    setTerminalRawMode(); 
    using clock = chrono::steady_clock;   
    auto nextTickTime = clock::now();
    const auto tickDuration = chrono::milliseconds(1000 / TICKS_PER_SEC);
    while (running) {
        handleInput();
        handleBombs();
        update();
        render();
        checkCollisions();
        checkVictoryCondition();

        nextTickTime += tickDuration;
        this_thread::sleep_until(nextTickTime);
        currentTick++;
    }
    restoreTerminal();
}

void handleInput();
void handleBombs();
void update();  
void render();
  
void checkCollisions();
void checkVictoryCondition();