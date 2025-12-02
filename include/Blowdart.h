#pragma once
#include "Item.h"
#include "Character.h"

const int DART_RANGE = 5;

using namespace std;

class Blowdart : public Item  {
private:
    int x, y;
    Dir dir;
    int remainingRange = DART_RANGE;
    bool active = true;
public:
    Blowdart():Item() {};
    Blowdart(Tile* tile) : Item(tile) {};
    Blowdart(int x, int y) : Item(x, y){};
    
    void move();
    bool isActive() const { return active; };
    void use(Character& user); 
    void update(Map& map, std::vector<Character*>& entities);
    char getSymbol() const override { return 'D'; }
    // 綠底 + 黑字
    const char* getColor() const override { return "\033[30;42m"; }
};
