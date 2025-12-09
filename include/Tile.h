#pragma once
#include <string>
#include "Item.h"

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
    Tile(int x, int y, bool blocked, TileStat stat)
        : x(x), y(y), blocked(blocked), groundItem(nullptr), stat(stat){}

    virtual ~Tile() = default;
    bool isBlocked() const { return blocked; }
    int getX() const { return x; }
    int getY() const { return y; }
    // 回傳代表此格的顯示字元
    virtual char getSymbol() const {
        if (groundItem != nullptr) return 'o';
        switch (stat) {
            case TileStat::Empty: return ' ';
            case TileStat::Wall: return '#';
            case TileStat::Box: return 'X';
            case TileStat::Explosion: return '*';
            case TileStat::Item: return groundItem ? groundItem->getSymbol() : 'o';
            default: return groundItem ? groundItem->getSymbol() : 'o';
        }
    }
    
    void setStat(TileStat s) { stat = s; }
    TileStat getStat() const { return stat; }
    
    void setGroundItem(Item* item) { 
        if (item == nullptr) { groundItem = nullptr; stat = TileStat::Empty; }
        else { stat = TileStat::Item; groundItem = item; }
    }
    // Return pointer without removing from tile
    Item* getGroundItem() const { 
        return groundItem;
    }
    // Remove and return the ground item
    Item* takeGroundItem() {
        Item* item = groundItem;
        groundItem = nullptr;
        stat = TileStat::Empty;
        return item;
    }
    
    virtual void render() const;

};



//木箱設置，但目前版本沒有木箱
/*class Box : public Tile {
public:
    Box(int x, int y) : Tile(x, y, true, TileStat::Box) {}
};
*/