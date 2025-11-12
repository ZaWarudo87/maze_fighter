#include "ItemManager.h"
#include "Map.h"
#include "Character.h"
#include <algorithm>
#include <iostream>

ItemManager::ItemManager(){
    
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
    for (auto* item : activeItems) {
        std::cout << "Item: " << item->getName()
                  << " (" << item->getX() << "," << item->getY() << ")\n";
    }
}

Item* ItemManager::getItemAt(int x, int y) {
    for (auto* item : activeItems)
        if (item->getX() == x && item->getY() == y)
            return item;
    return nullptr;
}
