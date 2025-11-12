#pragma once
#include "Item.h"

const int BOMB_RANGE = 5;

class Bomb : public Item {
private:
    int placedTick = 0;
    int fuseTicks = 3; // 炸彈引信時間 (可調)
    int range = BOMB_RANGE;
    vector<pair<int, int>> affectedTiles() const;
public:
    Bomb():Item() {};
    Bomb(int x, int y) : Item(x, y){};

    void use(Character& user); 

    void setPlacedTick(int tick) { placedTick = tick; }
    bool isExploded(int currentTick) const {
        return (currentTick - placedTick) >= fuseTicks;
    }
    void explode() const;
};
