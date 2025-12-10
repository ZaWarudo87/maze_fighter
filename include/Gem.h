#pragma once
#include "Item.h"

class Gem : public Item {
private:
    
public:
    Gem():Item() {}
    Gem(int x, int y) : Item(x, y){}
    Gem(Tile* t):Item(t, ItemType::GEM) {}
    string getSymbol() const override { return "G"; }
    // 紫底 + 白字 (更明顯)
    const char* getColor() const override { return "\033[37;45m"; }
};