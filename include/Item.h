#pragma once
#include <iostream>
#include "RenderConfig.h"
#include <string>
#include <vector>

using namespace std;

class Character;
class Map;
class Tile;

enum class ItemType { GEM, BOMB, DART, FIRE};

class Item {
protected:
    int x, y;
    ItemType type;
    int ownerID;
    bool active = false;
    bool depleted = false;
    int activeTick;
    int duration;
    char facing;
    int range;

    vector<Tile*> affecttedTiles;


public:
    Item() : x(0), y(0), ownerID(-1) {}
    Item(Tile* tile);
    Item(Tile* tile, ItemType t);
    Item(int x, int y) : x(x), y(y), ownerID(-1){}
    virtual ~Item() = default;

    int getX() const { return x; }
    int getY() const { return y; }
    char getfacing() const { return facing; }
    int getowner() const { return ownerID; }
    ItemType getType() const { return type; }
    bool isActive() const { return active; }
    void markDepleted() { depleted = true; }

    void setPosition(int nx, int ny) { x = nx; y = ny; }
    void setowner(int id) { ownerID = id; }
    void setfacing(char dir) { facing = dir; }
    void setActive(bool val) { active = val; }
    void beDumpped(int x_c, int y_c);

    virtual void beUsed(Character& user, int tick, vector<Tile*> affected);
    virtual string getSymbol() const { return "o"; }
    // ANSI color code (e.g. "\033[32m" for green)
    virtual const char* getColor() const { return "\033[0m"; }
    virtual vector<pair<int, int>> calaffectedTiles() const { return {}; }
    virtual vector<Tile*> getaffectedTiles() const { return affecttedTiles; }
    virtual vector<Item*> update(int currentTick);

    void render() const {
        // place cursor (map starts at line 2) and draw colored symbol occupying two columns
        int col = x * TILE_WIDTH + 1; // each tile is TILE_WIDTH chars wide
        int row = y + MAP_TOP;
        cout << "\033[" << row << ";" << col << "H" << getColor() << getSymbol() << ' ' << "\033[0m";

    }
public:
    bool isDepleted() const { return depleted; }
};