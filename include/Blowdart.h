#pragma once
#include "Item.h"
#include "Character.h"

const int DART_RANGE = 5;

using namespace std;

class Blowdart : public Item  {
private:

    int remainingRange = DART_RANGE;
    bool active = true;
public:
    Blowdart():Item() {};
    Blowdart(Tile* tile) : Item(tile, ItemType::DART) {};
    Blowdart(int x, int y) : Item(x, y){};
    
    void move();
    bool isActive() const { return active; };
    void beUsed(Character& user); 
    void update(Map& map, std::vector<Character*>& entities);
    // Provide a no-op override for the Item::update virtual signature
    vector<Item*> update(int currentTick) override { return {}; }
    char getSymbol() const override { return 'D'; }
    // 綠底 + 黑字
    const char* getColor() const override { return "\033[30;42m"; }
};
