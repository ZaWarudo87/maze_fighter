#include "Blowdart.h"

vector<Tile*> Blowdart::move(int currentTick) {
    vector<Tile*> changedTiles;
    
    if (affecttedTiles.size() <=1 ) return changedTiles;

    if(affecttedTiles[1]->isBlocked()){
        active = false;
        depleted = false;
        return changedTiles;
    }
    
    Tile* next = affecttedTiles[1];
    Tile* now = affecttedTiles[0];

    // 移動到下一格
    next->setGroundItem(this);
    now->setGroundItem(nullptr);
    
    setPosition(next->getX(), next->getY());
    affecttedTiles.erase(affecttedTiles.begin());
    
    // 記錄需要重繪的 tile
    changedTiles.push_back(now);  // 舊位置
    changedTiles.push_back(next); // 新位置
    
    return changedTiles;
}


void Blowdart::beUsed(Character& user, int tick, vector<Tile*> affected) {
    // 重置 owner，讓 item 能被渲染
    ownerID = -1;
    
    active = true;
    activeTick = tick; 
    affecttedTiles = affected;
    depleted = false;
}


vector<Item*> Blowdart::update(int currentTick) {
    if (!active) return {};
    
    // 檢查飛行是否結束（時間或距離限制）
    if (currentTick - activeTick >= duration * range) {
        // 飛行結束，停在原地
        active = false;
        depleted = false;  // 保留在原地，供下一個人拾取
        affecttedTiles.clear();
        return {};
    }
    
    // 每 duration ticks 移動一次
    if (keepTick >= duration) {
        keepTick = 0;
        vector<Tile*> changedTiles = move(currentTick);
        
        // 將變化的 tile 加入 affecttedTiles 以便 ItemManager 重繪
        this->affecttedTiles.insert(this->affecttedTiles.end(), changedTiles.begin(), changedTiles.end());
        
        if (!active) {
            // move 已停止飛行（撞牆或到終點）
            return {};
        }
    }
    
    keepTick++;
    return {};
}
