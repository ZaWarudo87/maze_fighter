#pragma once
#include <vector>
#include <memory>
#include "Tile.h"
#include "Item.h"
#include "Maze.h"

using namespace std;

enum class TileStat { Empty, Wall, Box, Explosion, item };

class Map {
private:
    int width, height;
    vector<vector<shared_ptr<Tile>>> grid;
public:
    Map();
    void generate();
    void dropItem(int x, int y, ItemType it);
    bool isBlocked(int x, int y) const;
    Tile& getTile(int x, int y);
    void draw() const;
    int getHeight() const { return height; }
    int getWidth() const { return width; }
    
};
