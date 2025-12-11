#include "Blowdart.h"

vector<Tile*> Blowdart::move(int currentTick) {
    vector<Tile*> changedTiles;
    active = true;
    // 沒有下一格可以移動
    if (affecttedTiles.size() <= 1) {
        active = false;
        depleted = false;
        return changedTiles;
    }

    Tile* now = affecttedTiles[0];
    Tile* next = affecttedTiles[1];
    
    // 檢查下一格是否是牆
    if(next->isBlocked()){
        // 撞牆，停在當前位置
        active = false;
        depleted = false;
        affecttedTiles.clear();
        return changedTiles;
    }
    
    // 記錄舊位置需要重繪
    changedTiles.push_back(now);
    
    // 清除舊位置的 groundItem
    if (now->getGroundItem() == this) {
        now->setGroundItem(nullptr);
    }
    
    // 移動到下一格
    setPosition(next->getX(), next->getY());
    next->setGroundItem(this);
    
    // 記錄新位置需要重繪
    changedTiles.push_back(next);
    
    // 移除已經離開的 tile
    affecttedTiles.erase(affecttedTiles.begin());
    
    return changedTiles;
}


void Blowdart::beUsed(Character& user, int tick, vector<Tile*> affected) {
    // 重置 owner，讓 item 能被渲染
    ownerID = -1;
    
    active = true;
    activeTick = tick; 
    affecttedTiles = affected;
    depleted = false;
    keepTick = 0;
    
    // 設定初始位置在第一格
    if (!affecttedTiles.empty()) {
        Tile* start = affecttedTiles[0];
        setPosition(start->getX(), start->getY());
        start->setGroundItem(this);
    }
}


vector<Item*> Blowdart::update(int currentTick) {
    if (!active) return {};
    
    // 【修改點】移除這段時間檢查，或是給予寬限時間
    // 原本的邏輯會導致飛鏢剛好到達時立刻失效
    /* if (currentTick - activeTick >= duration * range) {
        active = false;
        depleted = false; 
        affecttedTiles.clear();
        return {};
    }
    */
    
    // 改為完全依賴 move() 中的 affecttedTiles 耗盡來停止
    // 這樣飛鏢在到達最後一格時，會等待下一次移動判定才變為 inactive
    // 給予碰撞檢測足夠的窗口捕捉到 active = true
    
    // 每 duration ticks 移動一次
    if (keepTick >= duration) {
        keepTick = 0;
        changedTilesCache = move(currentTick);
    } else {
        changedTilesCache.clear();
    }
    
    keepTick++;
    return {};
}

vector<Tile*> Blowdart::getaffectedTiles() const {
    return changedTilesCache;
}