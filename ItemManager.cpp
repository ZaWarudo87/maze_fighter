#include "ItemManager.h"
#include "Map.h"
#include "Character.h"
#include <algorithm>
#include <iostream>

ItemManager::ItemManager(){
    
}

void ItemManager::makeItem(ItemType type, vector<Tile*> tiles, int currenttick) {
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
            case ItemType::FIRE:
                newItem = new Fire(tile, currenttick);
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

vector<Tile*> ItemManager::updateAll(Map& map, int tick) {
    vector<Tile*> needUpdate;
    
    // 記錄 DART 移動前的位置
    vector<pair<Item*, pair<int, int>>> dartPositions;
    for (auto& item : activeItems) {
        if (item->getType() == ItemType::DART && item->isActive()) {
            dartPositions.push_back({item, {item->getX(), item->getY()}});
        }
    }
    
    vector<Item*> temp;
    vector<Tile*> changedTiles;
    for (auto& item : activeItems) {
        vector<Item*> newItem = item->update(tick);
        changedTiles = item->getaffectedTiles();
        needUpdate.insert(needUpdate.end(), changedTiles.begin(), changedTiles.end());
        temp.insert(temp.end(), newItem.begin(), newItem.end());
    }
    
    // 檢查 DART 是否移動，如果移動了就記錄舊位置需要重繪
    for (auto& [dartItem, oldPos] : dartPositions) {
        int oldX = oldPos.first;
        int oldY = oldPos.second;
        int newX = dartItem->getX();
        int newY = dartItem->getY();
        
        if (oldX != newX || oldY != newY) {
            // DART 移動了，舊位置需要重繪
            Tile* oldTile = map.getTile(oldX, oldY);
            if (oldTile) needUpdate.push_back(oldTile);
            
            // 新位置也需要重繪
            Tile* newTile = map.getTile(newX, newY);
            if (newTile) needUpdate.push_back(newTile);
        }
    }

    // 然後清理耗盡的 item
    auto it = remove_if(activeItems.begin(), activeItems.end(), [&](Item* item) {
        if (!item->isDepleted()) return false;

        // 清除所在位置的 groundItem（如果還指向自己的話）
        Tile* tile = map.getTile(item->getX(), item->getY());
        if (tile && tile->getGroundItem() == item) {
            tile->setGroundItem(nullptr);  // Fire 會自動恢復被保存的 item
            needUpdate.push_back(tile);
        }

        // Bomb 需要安排重生
        if (item->getType() == ItemType::FIRE) {
            vector<Tile*> affected = item->getaffectedTiles();
            needUpdate.insert(needUpdate.end(), affected.begin(), affected.end());
        } else if (item->getType() == ItemType::BOMB) {
            waitingItem.push_back({ItemType::BOMB, tick + 300, item->getX(), item->getY()});
        }

        delete item; // free immediately
        return true; // remove from activeItems
    });

    // 真正縮小 vector 的大小
    activeItems.erase(it, activeItems.end());

    for (auto tile: needUpdate){
        if (tile) tile->setGroundItem(tile->getGroundItem()); // ensure state consistent; ground already cleared above
    }
    for (auto item: temp) {
        activeItems.push_back(item);
        Tile* t = map.getTile(item->getX(), item->getY());
        if (t) t->setGroundItem(item);
        needUpdate.push_back(t);
    }

    // handle pending respawns
    vector<pending> stillPending;
    for (const auto& p : waitingItem) {
        if (tick < p.dueTick) { stillPending.push_back(p); continue; }

        Tile* target = map.getEmptyTile(nullptr);
        if (target) {
            Item* newItem = nullptr;
            if (p.type == ItemType::BOMB) newItem = new Bomb(target);
            if (newItem) {
                activeItems.push_back(newItem);
                target->setGroundItem(newItem);
                needUpdate.push_back(target);
            }
        }
    }
    waitingItem.swap(stillPending);

    return needUpdate;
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
