#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "Character.h"
#include "Map.h"

using namespace std;

class Item {
protected:
    int x, y;
    int ownerID;

public:
    Item();
    Item(int x, int y) : x(x), y(y){}
    virtual ~Item() = default;

    int getX() const { return x; }
    int getY() const { return y; }
    void setPosition(int nx, int ny) { x = nx; y = ny; }

    string getName() const { return name; }
    bool isDepleted() const { return usesLeft <= 0; }

    virtual void use(Character& user);
};
