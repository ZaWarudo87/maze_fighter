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
    Item *preservedItem;  // 保存被 fire 覆蓋的 item

public:
    Tile(int x, int y, bool blocked, TileStat stat)
        : x(x), y(y), blocked(blocked), groundItem(nullptr), preservedItem(nullptr), stat(stat){}

    virtual ~Tile() = default;
    bool isBlocked() const { return blocked; }
    int getX() const { return x; }
    int getY() const { return y; }
    // 回傳代表此格的顯示字元
    virtual string getSymbol() const {
        if (groundItem != nullptr) return "o";
        switch (stat) {
            case TileStat::Empty: return " ";
            case TileStat::Wall: return"#";
            case TileStat::Box: return "X";
            case TileStat::Explosion: return "*";
            case TileStat::Item: return groundItem ? groundItem->getSymbol() : "o";
            default: return groundItem ? groundItem->getSymbol() : "o";
        }
    }
    
    void setStat(TileStat s) { stat = s; }
    TileStat getStat() const { return stat; }
    
    void setGroundItem(Item* item) { 
        if (item == nullptr) {
            // 如果要清空，檢查是否有保存的 item 需要恢復
            if (preservedItem != nullptr) {
                groundItem = preservedItem;
                preservedItem = nullptr;
                stat = TileStat::Item;
            } else {
                groundItem = nullptr;
                stat = TileStat::Empty;
            }
        } else {
            // Fire 或 Dart 覆蓋時，暫存原本的 item，離開後恢復
            if ((item->getType() == ItemType::FIRE || item->getType() == ItemType::DART) &&
                groundItem != nullptr && groundItem != item) {
                preservedItem = groundItem;
            }
            stat = TileStat::Item;
            groundItem = item;
            item->setPosition(x, y);
        }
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
    
    // 取得被保存的 item
    Item* getPreservedItem() const { return preservedItem; }
    
    // 清除被保存的 item（不刪除對象）
    void clearPreservedItem() { preservedItem = nullptr; }
    
    virtual void render() const;

};



//木箱設置，但目前版本沒有木箱
/*class Box : public Tile {
public:
    Box(int x, int y) : Tile(x, y, true, TileStat::Box) {}
};
*/