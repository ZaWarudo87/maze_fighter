#include "CharacterManager.h"
#include <iostream>
#include <algorithm>

CharacterManager::~CharacterManager() {
    clearAll();
}

void CharacterManager::addCharacter(Character* c) {
    characters.push_back(c);
}

void CharacterManager::removeCharacter(Character* c) {
    characters.erase(std::remove(characters.begin(), characters.end(), c), characters.end());
    delete c;
}

void CharacterManager::clearAll() {
    for (auto* c : characters)
        delete c;
    characters.clear();
}

void CharacterManager::updateAll(Map& map, ItemManager& items, int tick) {
    for (auto* c : characters) {
        if (c->isStunned()) continue;
        c->update(tick);

        // 簡單範例：角色撿取地上道具
        Item* item = map.getTile(c->getX(), c->getY())->getGroundItem();
        if (item) {
            c->pickItem(item);
            map.getTile(c->getX(), c->getY())->setGroundItem(nullptr);
            items.removeItem(item);
            std::cout << "Character picked up " << item->getName() << "\n";
        }
    }
}

void CharacterManager::renderAll() const {
    for (auto* c : characters)
        c->render();
}

Character* CharacterManager::getCharacterAt(int x, int y) {
    for (auto* c : characters)
        if (c->getX() == x && c->getY() == y)
            return c;
    return nullptr;
}
