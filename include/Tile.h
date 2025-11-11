#pragma once
#include <string>

using namespace std;



class Tile {
protected:
    int x, y;
    bool blocked;
    TileStat stat;
    Item *groundItem;

public:
    Tile(int x, int y, bool blocked, Item *item)
        : x(x), y(y), blocked(blocked), groundItem(item) {}

    virtual ~Tile() = default;
    virtual bool isBlocked() const { return blocked; }
};

class Wall : public Tile {
public:
    Wall(int x, int y) : Tile(x, y, true, '#') {}
};

//木箱設置，但目前版本沒有木箱
/*class Crate : public Tile {
private:
    bool hasItem;

public:
    //Crate(int x, int y) : Tile(x, y, true, '▒'), hasItem(false) {}
    void setItem(bool val) { hasItem = val; }
};*/
