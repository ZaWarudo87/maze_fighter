#pragma once
#include "Item.h"

const int DART_RANGE = 5;

using namespace std;

class Blowdart {
private:
    int x, y;
    Dir dir;
    int remainingRange = DART_RANGE;
    bool active = true;
public:
    Blowdart(int startX, int startY, Dir direction)
        : x(startX), y(startY), dir(direction) {}
    
    void move();
    bool isActive() const { return active; }
    void use(Character& user); 
    void update(Map& map, std::vector<Character*>& entities);
};
