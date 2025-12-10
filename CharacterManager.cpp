#include "CharacterManager.h"
#include <iostream>
#include <algorithm>
#include "Map.h"

void CharacterManager::init(Map& map) {
    // 預期 4 名角色，若數量不足或超過，僅處理前 4 名
    const int expected = 4;
    if ((int)characters->size() < expected) {
        cerr << "Warning: init expects 4 characters, got " << characters->size() << endl;
    }

    const int width = map.getGridWidth();
    const int height = map.getGridHeight();
    if (width <= 2 || height <= 2) return; // 保護性判斷

    // 四個角落的目標座標（以 (1,1) 為左上起點，對稱到四角）
    vector<pair<int,int>> targets = {
        {1, 1},
        {width - 2, 1},
        {1, height - 2},
        {width - 2, height - 2}
    };

    for (int i = 0; i < characters->size(); i++) {
        (*characters)[i]->setPosition(targets[i].first, targets[i].second); // 初始位置設為無效
    }
}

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
void CharacterManager::updateAll(Map game_map, int tick) {
    for (auto* c : *characters) {
        Tile* tile = game_map.getTile(c->getX(), c->getY());
        c->update(tile, tick);
    }
}
void CharacterManager::renderAll() const {
    for (auto* c : *characters) {
        if (c->getLives() > 0) {
            c->render();
        }
    }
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
