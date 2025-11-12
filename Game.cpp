#pragma once
#include "Game.h"

using namespace std;

Game::Game() : running(true), map() {}

void Game::init(int numPlayers, Character** players) {
    makeItems();
    addPlayer(numPlayers, players);

};
void Game::gameLoop(){
    int currentTick = 0;

    while (running) {
        handleInput();
        handleBombs();
        update();
        render();
        checkCollisions();
        checkVictoryCondition();

        currentTick++;
    }
}

void Game::makeItems() {
    //在 Item manager 裡放置道具(鑽石*5, 炸彈*10, 吹箭*10)
    for (int i = 0; i < GEM; i++) {
        Item* gem = new Gem();
        itemManager.addItem(gem);
    }
    for (int i = 0; i < BOMB; i++) {
        Item* bomb = new Bomb();
        itemManager.addItem(bomb);
    }
    for (int i = 0; i < DART; i++) {
        Item* dart = new Blowdart();
        itemManager.addItem(dart);
    }

}
void Game::addPlayer(int num, Character** player){
    for (int i = 0; i < num; i++){
        characterManager.addCharacter(player[i]);
    }
    if (num = 4 - num > 0){
        for (int j = 0; j < 4 - num; j++){
            Character* bot = new Bot(num + j, "Bot_" + to_string(num + j));
            characterManager.addCharacter(bot);
        }
    }
}

void Game::handleInput(){
    if (InputManager::keyPressed()) {
        char key = InputManager::getKey();

    }
}}
void handleBombs();
void update();  
void render();
  
void checkCollisions();
void checkVictoryCondition();