#include "ItemManager.h"
#include "Map.h"
#include "Character.h"
#include <algorithm>
#include <iostream>

ItemManager::ItemManager(){
    
}

void ItemManager::makeItem(ItemType type, vector<Tile*> tiles) {
    Item* newItem = nullptr;
    for (auto& tile : tiles) {
        switch (type) {
            case ItemType::GEM:
                newItem = new Gem(tile);
                break;
            case ItemType::BOMB:
                newItem = new Bomb(tile);
                break;
            case ItemType::DART:
                newItem = new Blowdart(tile);
                break;
        }
        if (newItem) {
            activeItems.push_back(newItem);
            tile->setGroundItem(newItem);
        }
    }
}

ItemManager::~ItemManager() {
    clearAll();
}

void ItemManager::addItem(Item* item) {
    activeItems.push_back(item);
}

void ItemManager::removeItem(Item* item) {
    activeItems.erase(std::remove(activeItems.begin(), activeItems.end(), item), activeItems.end());
    delete item;
}

void ItemManager::clearAll() {
    for (auto* item : activeItems)
        delete item;
    activeItems.clear();
}

void ItemManager::updateAll(Map& map, std::vector<Character*>& chars, int tick) {
    for (auto* item : activeItems) {
        if (item->isDepleted()) {
            map.getTile(item->getX(), item->getY())->setGroundItem(nullptr);
            removeItem(item);
        }
    }
}

void ItemManager::renderAll() const {
    // 每個 item 自行負責顯示其顏色與符號
    for (auto* item : activeItems) {
        if (item && item->getowner() < 0) item->render();
    }
    cout << flush;
}

Item* ItemManager::getItemAt(int x, int y) {
    for (auto* item : activeItems)
        if (item->getX() == x && item->getY() == y)
            return item;
    return nullptr;
}
