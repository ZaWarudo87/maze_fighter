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
    vector<Tile*> changedTilesCache;  // 緩存變化的 tiles
public:
    Blowdart():Item() {};
    Blowdart(Tile* tile) : Item(tile, ItemType::DART) {};
    Blowdart(Tile* tile, int tick) : Item(tile, ItemType::DART) { activeTick = tick; };
    Blowdart(int x, int y) : Item(x, y){ };
    
    vector<Tile*> move(int currentTick);
    bool isActive() const { return active; };
    void beUsed(Character& user, int tick, vector<Tile*> affected = {}) override;
    // Override Item::update to return vector<Item*>
    vector<Item*> update(int currentTick) override;
    vector<Tile*> getaffectedTiles() const override;  // 返回變化的 tiles
    string getSymbol() const override { 
        if (!active) return "D";
        switch (facing)
        {
        case 'w':
            return "\u2191";
            break;
        case 's':
            return "\u2193";
            break;
        case 'a':
            return "\u2190";
            break;
        case 'd':
            return "\u2192";
            break;
        default:
            return "D";
            break;
        }
     
    }
    // 綠底 + 黑字
    const char* getColor() const override { return (!active) ? "\033[30;42m" : "\033[31;40m"; }
};