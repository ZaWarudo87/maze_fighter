#pragma once
#include <vector>
#include <memory>
#include "Map.h"
#include "Character.h"
#include "Item.h"
#include "Renderer.h"

using namespace std;

class Game {
private:
    bool running;
    int currentTick = 0;
    int frameDelay = 100; // 毫秒

    Map map;
    vector<shared_ptr<Character>> participants;
    vector<shared_ptr<Item>> droppedItems;

    Renderer renderer;

    void handleInput();
    void handleBombs();
    void update();
    void render();
    
    void checkCollisions();
    void checkVictoryCondition();

public:
    Game();

    void init();
    void gameLoop();
};
