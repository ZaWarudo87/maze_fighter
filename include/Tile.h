#pragma once
#include <string>

using namespace std;

class Item;
enum class TileStat { Empty, Wall, Box, Explosion, Item };

class Tile {
protected:
    int x, y;
    bool blocked;
    TileStat stat;
    Item *groundItem;

public:
    Tile(int x, int y, bool blocked, TileStat stat = TileStat::Empty)
        : x(x), y(y), blocked(blocked), groundItem(nullptr){}

    virtual ~Tile() = default;
    bool isBlocked() const { return blocked; }
    
    void setStat(TileStat s) { stat = s; }
    TileStat getStat() const { return stat; }
    
    void setGroundItem(Item* item) { groundItem = item; }
    Item* getGroundItem() const { return groundItem; }
    
    virtual void render() const;

};



//木箱設置，但目前版本沒有木箱
/*class Box : public Tile {
public:
    Box(int x, int y) : Tile(x, y, true, TileStat::Box) {}
};
*/