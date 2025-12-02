#include "CharacterManager.h"
#include <iostream>
#include <algorithm>
#include "Map.h"

CharacterManager::~CharacterManager() {
    clearAll();
    delete characters;
}
void CharacterManager::Bind(CharacterManager* cm, int playerID) {
    this-> characters = cm->characters;
    this-> localPlayerID = playerID;
}

// 增減角色
void CharacterManager::addCharacter(Character* c) {
    characters->push_back(c);
}
void CharacterManager::removeCharacter(Character* c) {
    characters->erase(remove(characters->begin(), characters->end(), c), characters->end());
    delete c;
}
void CharacterManager::clearAll() {
    for (auto* c : *characters)
        delete c;
    characters->clear();
}

// 更新
void CharacterManager::updateAll(int tick) {
    for (auto* c : *characters) {
        if (c->isStunned() || !c->getLives()) continue;
        c->update(tick);
    }
}
void CharacterManager::renderAll() const {
    for (auto* c : *characters)
        c->render();
}

// 獲取
Character* CharacterManager::getCharacterAt(int x, int y) {
    for (auto* c : *characters)
        if (c->getX() == x && c->getY() == y)
            return c;
    return nullptr;
}
Character* CharacterManager::getPlayer_ID(int id){
    for (auto* c : *characters) {
        if (c->getId() == id) return c;
    }
    return nullptr;
}

// 移動
bool CharacterManager::moveCharacter(char dir) {
    Character* c = getPlayer_ID(localPlayerID);
    if (c) {
        c->move(dir);
        return true;
    }
    return false;
}


/*
if (!c) return false;
    int tx = c->getX();
    int ty = c->getY();
    switch (dir) {
        case ActionType::MOVE_UP:    ty = (ty > 0) ? ty - 1 : ty; break;
        case ActionType::MOVE_DOWN:  ty = (ty < map.getGridHeight()-1) ? ty + 1 : ty; break;
        case ActionType::MOVE_LEFT:  tx = (tx > 0) ? tx - 1 : tx; break;
        case ActionType::MOVE_RIGHT: tx = (tx < map.getGridWidth()-1) ? tx + 1 : tx; break;
    }

    // bounds check
    if (tx < 0 || ty < 0 || tx >= map.getGridWidth() || ty >= map.getGridHeight()) return false;

    Tile* t = map.getTile(tx, ty);
    if (!t) return false;
    // blocked (wall, box, etc.)
    if (t->isBlocked()) return false;

    // occupied by other character
    Character* other = getCharacterAt(tx, ty);
    if (other && other != c) return false;

    // move
    c->setPosition(tx, ty);
    return true;
*/