#pragma once
#include "Item.h"

class Gem : public Item {
private:
    
public:
    Gem():Item() {}
    Gem(int x, int y) : Item(x, y){}
    Gem(Tile* t):Item(t) {}
    char getSymbol() const override { return 'G'; }
    // 綠底 + 黑字 (更明顯)
    const char* getColor() const override { return "\033[30;42m"; }
};