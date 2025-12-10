#pragma once
#include <vector>
#include <memory>
#include <utility>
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
#include "Fire.h"


using namespace std;

class Game {
private:
    bool running;
    int currentTick = 0;
    int frameDelay = 200; // 毫秒 (slower for visibility)

    Map game_map;
    CharacterManager characterManager;
    ItemManager itemManager;
    Renderer renderer;
    int localPlayerID = 0;

    void makeItems();
    void addPlayer(int num, Character** player);
    void handleInput();
    void handleMove(char key);
    void handleSelect(char key);
    void handleItemUse(char key);
    void handleBombs();
    void update();
    void render();
    void renderset();
    void checkCollisions();
    void checkVictoryCondition();

public:
    Game();

    void init(int numPlayers = 0, Character** players = nullptr);
    void gameLoop();
    void testInit(int numPlayers = 1);
    void runTests(int numPlayers);
};
