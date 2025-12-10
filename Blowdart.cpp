#include "Blowdart.h"

Tile* Blowdart::move(int currentTick) {
    if (affecttedTiles.empty()) return nullptr;
    
    // 第一次移動時，清除起始位置的 dart
    if (affecttedTiles[0]->getGroundItem() == this) {
        affecttedTiles[0]->setGroundItem(nullptr);
    }
    
    // 嘗試移動到下一個 tile
    if (affecttedTiles.size() > 1) {
        Tile* nextTile = affecttedTiles[1];
        
        // 檢查下一格是否被阻擋或有角色
        if (nextTile->isBlocked()) {
            // 撞牆，停在當前位置
            active = false;
            depleted = false;  // 保留在原地，不清除
            return affecttedTiles[0];
        }
        
        // 檢查是否有角色在該位置
        // (需要傳入 CharacterManager 來檢查，這裡假設已檢查)
        
        // 移動到下一格
        nextTile->setGroundItem(this);
        setPosition(nextTile->getX(), nextTile->getY());
        
        // 更新 affecttedTiles，移除已經過的 tile
        affecttedTiles.erase(affecttedTiles.begin());
        
        return nextTile;
    }
    
    // 飛行到終點，停在原地
    active = false;
    depleted = false;  // 保留在原地
    return affecttedTiles[0];
}


void Blowdart::beUsed(Character& user, int tick, vector<Tile*> affected) {
    // placeholder: mark as inactive
    active = true;
    activeTick = tick; 
    affecttedTiles = affected;
}


vector<Item*> Blowdart::update(int currentTick) {
    if (!active) return {};
    
    // 檢查飛行是否結束（時間或距離限制）
    if (currentTick - activeTick >= duration * range) {
        // 飛行結束，停在原地
        active = false;
        depleted = false;  // 保留在原地，供下一個人拾取
        return {};
    }
    
    // 每 duration ticks 移動一次
    if (keepTick >= duration) {
        keepTick = 0;
        Tile* result = move(currentTick);
        if (!active) {
            // move 已停止飛行（撞牆或到終點）
            return {};
        }
    }
    
    keepTick++;
    return {};
}
