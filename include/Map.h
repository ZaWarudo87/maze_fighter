#pragma once
#include <vector>
#include <memory>
#include "Tile.h"
#include "Item.h"
#include "Maze.h"
#include "CharacterManager.h"
#include "ItemManager.h"
#include "Gem.h"
#include "Bomb.h"
#include "Blowdart.h"

using namespace std;

const int GEM = 5;
const int BOMB = 10;
const int DART = 10;

class Map {
private:
    int width, height;
    vector<vector<Tile*>> grid;

public:
    Map();
    void generate();
    void dropItem(Tile* grid, Item* item);
    Tile* getTile(int x, int y);
    void draw() const;
    int getHeight() const { return height; }
    int getWidth() const { return width; }
    
};
