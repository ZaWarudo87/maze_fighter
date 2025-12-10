#pragma once
#include "Item.h"

const int BOMB_RANGE = 5;
const int EXPLOSION = 200;

class Bomb : public Item {
private:
    int placedTick = 0;
    int fuseTicks = EXPLOSION; // 炸彈引信時間 (可調)
    int range = BOMB_RANGE;
public:
    Bomb():Item() {}
    Bomb(Tile* tile) : Item(tile, ItemType::BOMB) {}
    Bomb(int x, int y) : Item(x, y){}

    void beUsed(Character& user, int tick, vector<Tile*> affected); 
    vector<pair<int, int>> calaffectedTiles() const ;
    void setPlacedTick(int tick) { placedTick = tick; }
    bool isExploded(int currentTick) const {
        return (currentTick - placedTick) >= fuseTicks;
    }
    vector<Item*> update(int currentTick);
    vector<Item*> explode(int currentTick) const;
    string getSymbol() const override { return "B"; }
    // 綠底 + 黑字
    const char* getColor() const override { return (!active) ? "\033[30;42m" : "\033[37;41m";}
};
