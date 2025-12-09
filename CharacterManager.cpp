#include "CharacterManager.h"
#include <iostream>
#include <algorithm>
#include "Map.h"

CharacterManager::~CharacterManager() {
    clearAll();
    delete characters;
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
