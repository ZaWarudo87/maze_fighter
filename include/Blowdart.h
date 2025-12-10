#pragma once
#include "Item.h"
#include "Character.h"

const int DART_RANGE = 5;
const int DART_DURATION = 5;
using namespace std;

class Blowdart : public Item  {
private:

    int range = DART_RANGE;
    bool active = false;
    ItemType type = ItemType::DART; 
    int duration = DART_DURATION;
    int keepTick = 0;
public:
    Blowdart():Item() {};
    Blowdart(Tile* tile) : Item(tile, ItemType::DART) {};
    Blowdart(Tile* tile, int tick) : Item(tile, ItemType::DART) { activeTick = tick; };
    Blowdart(int x, int y) : Item(x, y){ };
    
    Tile* move(int currentTick);
    bool isActive() const { return active; };
    void beUsed(Character& user, int tick, vector<Tile*> affected = {}) override;
    // Override Item::update to return vector<Item*>
    vector<Item*> update(int currentTick) override ;
    string getSymbol() const override { return (!active) ? "D" : "\u2191"; }
    // 綠底 + 黑字
    const char* getColor() const override { return (!active) ? "\033[30;42m" : "\033[31;40m"; }
};
