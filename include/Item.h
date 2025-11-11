#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "Character.h"
#include "Map.h"

using namespace std;

class Character; // forward declare

enum class ItemType { Bomb, Blowdart, Gem, None };

class Item {
protected:
    int x, y;
    string name;
    int usesLeft;

public:
    Item(string name, int uses) : name(name), usesLeft(uses) {}
    virtual ~Item() = default;

    int getX() const { return x; }
    int getY() const { return y; }

    virtual void use();
    string getName() const { return name; }
    bool isDepleted() const { return usesLeft <= 0; }
};
