#pragma once
#include <iostream>
#include "RenderConfig.h"
#include <string>
#include <vector>

using namespace std;

class Character;
class Map;
class Tile;

enum class ItemType { GEM, BOMB, DART };

class Item {
protected:
    int x, y;
    ItemType type;
    int ownerID;
    bool depleted = false;
    string name = "Item";

public:
    Item() : x(0), y(0), ownerID(-1) {}
    Item(Tile* tile);
    Item(Tile* tile, ItemType t);
    Item(int x, int y) : x(x), y(y), ownerID(-1){}
    virtual ~Item() = default;

    int getX() const { return x; }
    int getY() const { return y; }
    int getowner() const { return ownerID; }
    ItemType getType() const { return type; }

    void setPosition(int nx, int ny) { x = nx; y = ny; }
    void setowner(int id) { ownerID = id; }
    void beDumpped(int x_c, int y_c);

    virtual void use(Character& user);
    virtual char getSymbol() const { return 'o'; }
    // ANSI color code (e.g. "\033[32m" for green)
    virtual const char* getColor() const { return "\033[0m"; }
    virtual bool isDepleted() const { return depleted; }
    virtual std::string getName() const { return name; }
    void render() const {
        // place cursor (map starts at line 2) and draw colored symbol occupying two columns
        int col = x * TILE_WIDTH + 1; // each tile is TILE_WIDTH chars wide
        int row = y + MAP_TOP;
        cout << "\033[" << row << ";" << col << "H" << getColor() << getSymbol() << ' ' << "\033[0m";
    }
};
