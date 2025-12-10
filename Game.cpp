#pragma once
#include "Game.h"
#include <random>
#include <thread>
#include <chrono>

using namespace std;

Game::Game() : running(true) {
}

void Game::init(int numPlayers, Character** players) {
    
    addPlayer(numPlayers, players);
    characterManager.init(game_map);
    makeItems();
    
};
void Game::gameLoop(){
    // use member currentTick (not a local shadow) so HUD/time stays in sync
    // initialize input for interactive session
    InputManager::init();
    renderer.hideCursor();
    while (running) {
        handleInput();
        handleBombs();
        update();
        render();
        checkCollisions();
        checkVictoryCondition();

        currentTick++;
        // pause between frames so movement and rendering are observable
        this_thread::sleep_for(chrono::milliseconds(frameDelay));
    }
    // restore terminal before exiting loop
    InputManager::restore();
    renderer.showCursor();
}

void Game::makeItems() {

    auto Tiles = game_map.getEmptyTiles(GEM, &characterManager);
    if (!Tiles.empty()) { itemManager.makeItem(ItemType::GEM, Tiles); }

    Tiles = game_map.getEmptyTiles(BOMB, &characterManager);
    if (!Tiles.empty()) { itemManager.makeItem(ItemType::BOMB, Tiles); }

    Tiles = game_map.getEmptyTiles(DART, &characterManager);
    if (!Tiles.empty()) { itemManager.makeItem(ItemType::DART, Tiles); }
}
void Game::addPlayer(int num, Character** player){
    for (int i = 0; i < num; i++){
        characterManager.addCharacter(player[i]);
    }
    int botsToAdd = 4 - num;
    if (botsToAdd > 0) {
        for (int j = 0; j < botsToAdd; j++){
            Character* bot = new Bot(num + j, "Bot_" + to_string(num + j));
            characterManager.addCharacter(bot);
        }
    }
}

void Game::handleInput(){
    if (InputManager::keyPressed()) {
        char key = InputManager::getKey();
        int keyType = InputManager::classifyKey(key);

        switch (keyType) {
            case 0:  // ESC
                running = false;
                return;
                break;
            case 1:  // movement
                handleMove(key);
                break;
            case 2:  // item select
                handleSelect (key);
                break;
            case 3: // item use
                handleItemUse(key);
                break;
            default: break;
        }
    }
}

void Game::handleMove(char key){
    Character* player0 = characterManager.getPlayer_ID(localPlayerID);
    if (player0->getLives() <= 0) return; // dead players do not respond
    int ox = player0->getX();
    int oy = player0->getY();
    player0->move(key);
    Tile* newLoc = game_map.getTile(player0->getX(), player0->getY());
    if (!newLoc->isBlocked()) {
                if (newLoc->getStat() == TileStat::Item && player0->getInventoryCount() < MAX_INVENTORY) {
                    // takeGroundItem removes the item from the tile and returns it
                    player0->pickItem(newLoc->takeGroundItem());
            renderer.drawTileAt(game_map, newLoc);
        }
        renderer.drawTileAt(game_map, ox, oy);
        player0->render();
    } else {
        player0->setPosition(ox, oy); // revert position if move blocked
    }
}
void Game::handleSelect (char key){
    Character* player0 = characterManager.getPlayer_ID(localPlayerID);
    if (player0->getLives() <= 0) return; // ignore selection when dead
    int index = key - '1';
    if (index >= 0 && index < player0->getInventoryCount()) {
        player0->selectItem(index);
        renderer.drawHUD(characterManager, game_map, currentTick);
        Character* localPlayer = characterManager.getPlayer_ID(localPlayerID);
        renderer.drawFooter(game_map, localPlayer);
    }
}
void Game::handleItemUse(char key){
    Character* player0 = characterManager.getPlayer_ID(localPlayerID);
    if (player0->getLives() <= 0) return; // ignore item actions when dead
    switch(key){
        case ' ': // drop
        {
            Tile* t = game_map.getTile(player0->getX(), player0->getY());
            player0->dumpItem(t);
            break;
        }
        case 'f': case 'F': // use
        {
            Item* i = player0->getItem();
            if (i == nullptr) break;
            Tile* t = game_map.getTile(player0->getX(), player0->getY());
            
            i->setPosition(player0->getX(), player0->getY());
            t->setGroundItem(i);

            vector<Tile*> tiles = game_map.getTiles(t);
            player0->useItem(t, currentTick, tiles);
            //cout << "press F\n";
            //if(!tiles.empty()) itemManager.makeItem(ItemType::FIRE, tiles, currentTick);
            break;
        }
        default:
            break;
    }
}
void Game::handleBombs(){}
void Game::update(){
    // Update characters (check for fire damage) first
    characterManager.updateAll(game_map, currentTick);
    
    // Update items (fires, etc.) and redraw any tiles that changed state
    vector<Tile*> dirty = itemManager.updateAll(game_map, currentTick);
    if (!dirty.empty()) {
        renderer.drawTileAt(game_map, dirty);
    }
}
void Game::render(){
    
    // Incremental render: only update HUD and entities; map background is kept as-is
    renderer.drawHUD(characterManager, game_map, currentTick);
    // items
    itemManager.renderAll();
    // Explicitly clear tiles of dead characters to remove stale symbols
    vector<Tile*> deadTiles;
    for (auto* c : characterManager.getAll()) {
        if (c->getLives() <= 0) {
            Tile* t = game_map.getTile(c->getX(), c->getY());
            if (t) deadTiles.push_back(t);
        }
    }
    if (!deadTiles.empty()) {
        renderer.drawTileAt(game_map, deadTiles);
    }
    // Render only alive characters
    characterManager.renderAll();
    // draw footer with instructions
    Character* localPlayer = characterManager.getPlayer_ID(localPlayerID);
    renderer.drawFooter(game_map, localPlayer);
}
void Game::renderset(){
    renderer.clear();
    currentTick = 0;
    renderer.hideCursor();
    renderer.drawMap(game_map);
    render();
}
void Game::checkCollisions(){}
void Game::checkVictoryCondition(){}

// 角色移動測試
void Game::runTests(int numPlayers) {

    Player**players = new Player * [numPlayers];
    players[0] = new Player(1, 1, 0);
    localPlayerID = 0;
    init(numPlayers, (Character**)players);
    renderset();
    this_thread::sleep_for(chrono::milliseconds(700));

    Player* p = dynamic_cast<Player*>(characterManager.getPlayer_ID(0));
    InputManager::init();
    bool testing = true;
    while (testing && running) {
        
        handleInput();      
        currentTick++;

        renderer.drawHUD(characterManager, game_map, currentTick);
        renderer.drawTileAt(game_map, itemManager.updateAll(game_map, currentTick));
        itemManager.renderAll();
        characterManager.updateAll(game_map, currentTick);
        characterManager.renderAll();
        renderer.drawFooter(game_map, p);

        this_thread::sleep_for(chrono::milliseconds(20));
        if (currentTick >= 10000) {
            testing = false;
        }
    }
    InputManager::restore();
    renderer.showCursor();
    // final render
    renderer.clear();
    render();
}
