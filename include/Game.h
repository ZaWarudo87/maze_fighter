#pragma once
#include <vector>
#include <memory>
#include "Map.h"
#include "CharacterManager.h"
#include "ItemManager.h"
#include "InputManager.h"
#include "Renderer.h"
#include "Character.h"
#include "Bot.h"
#include "Player.h"
#include "Item.h"
#include "Gem.h"
#include "Bomb.h"
#include "Blowdart.h"


using namespace std;

class Game {
private:
    bool running;
    int currentTick = 0;
    int frameDelay = 100; // 毫秒

    Map map;
    CharacterManager characterManager;
    ItemManager itemManager;
    Renderer renderer;

    void makeItems();
    void addPlayer(int num, Character** player);
    void handleInput();
    void handleBombs();
    void update();
    void render();
    
    void checkCollisions();
    void checkVictoryCondition();

public:
    Game();

    void init(int numPlayers, Character** players);
    void gameLoop();
};
