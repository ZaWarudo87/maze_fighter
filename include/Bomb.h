#pragma once
#include "Item.h"

const int BOMB_RANGE = 5;

class Bomb : public Item {
private:
    int placedTick = 0;
    int fuseTicks = 3; // 炸彈引信時間 (可調)
    int range = BOMB_RANGE;
    string name = "Bomb";
    vector<pair<int, int>> affectedTiles() const;
public:
    Bomb():Item() {}
    Bomb(Tile* tile) : Item(tile, ItemType::BOMB) {}
    Bomb(int x, int y) : Item(x, y){}

    void use(Character& user); 

    void setPlacedTick(int tick) { placedTick = tick; }
    bool isExploded(int currentTick) const {
        return (currentTick - placedTick) >= fuseTicks;
    }
    void explode() const;
    char getSymbol() const override { return 'B'; }
    // 綠底 + 黑字
    const char* getColor() const override { return "\033[30;42m"; }
};
