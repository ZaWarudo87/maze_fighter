#pragma once
#include "Item.h"

class Gem : public Item {
private:
    
public:
    Gem():Item() {}
    Gem(int x, int y) : Item(x, y){}
};