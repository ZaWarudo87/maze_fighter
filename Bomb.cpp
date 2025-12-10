#include "Bomb.h"
#include "Fire.h"
#include "Character.h"
#include <iostream>

void Bomb::beUsed(Character& user,int  tick, vector<Tile*> tiles) {
    ownerID = -1;  // 重置 owner，讓 item 能被渲染
    active = true;
    affecttedTiles = tiles;
    activeTick = tick;
}

vector<Item*> Bomb::explode(int currentTick) const {
    vector<Item*> fires;
    for (auto t: affecttedTiles){
        Item* fire = new Fire(t, currentTick);
        fires.push_back(fire);
        t->setGroundItem(fire);
    }
    return fires;
}

vector<pair<int, int>> Bomb::calaffectedTiles() const {
    vector<pair<int, int>> tiles;
    for (int dx = -range; dx <= range; ++dx) {
        tiles.push_back({dx + x, y});
    }
    for (int dy = -range; dy <= range; ++dy) {
        tiles.push_back({x, dy + y});
    }
    return tiles;
}

vector<Item*> Bomb::update(int currentTick){
    vector<Item*> fires;
    if (!active) return fires;
    if (currentTick - activeTick >= fuseTicks) { //放置 3 秒後引爆
        // 先標記為耗盡，這樣 ItemManager 會在下一輪清理
        depleted = true;
        active = false;
        
        // 產生火焰
        fires = explode(currentTick);
    }
    return fires;
}