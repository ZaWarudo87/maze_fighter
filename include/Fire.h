#pragma once
#include <iostream>
#include "Item.h"

const int FIRE_DURATION = 50;

class Fire : public Item {
public:
    Fire(Tile* tile) : Item(tile, ItemType::FIRE) { duration = FIRE_DURATION; }
    Fire(Tile* tile, int currentTick): Item(tile, ItemType::FIRE){
        this->active = true;
        this->activeTick = currentTick;
        this->duration = FIRE_DURATION;
        this->affecttedTiles.push_back(tile);
    }

    // 覆寫 Item::update: 檢查存活時間，時間到則標記耗盡
    vector<Item*> update(int currentTick) override {
        if (!active) return {};
        if (currentTick - activeTick >= duration) {
            depleted = true;
            active = false;
            
        }
        return {};
    }

    string getSymbol() const override { return (!depleted) ? "X" : " "; }
    const char* getColor() const override { return (depleted) ? "" : "\033[30;41m";}
};