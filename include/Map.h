#pragma once
#include <vector>
#include <memory>
#include <random>
#include <algorithm>
#include "Tile.h"
#include "Item.h"
#include "Maze.h"
#include "Gem.h"
#include "Bomb.h"
#include "Blowdart.h"
#include "Fire.h"

class CharacterManager;
class ItemManager;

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
    Tile* getTile(int x, int y) const;
    void draw() const;
    int getHeight() const { return height; }
    int getWidth() const { return width; }
    // 取得實際 grid 的寬/高 (用於渲染與索引)
    int getGridWidth() const { return grid.empty() ? 0 : (int)grid[0].size(); }
    int getGridHeight() const { return (int)grid.size(); }
    vector<Tile*> getEmptyTiles(int num, CharacterManager* characterManager, int maxAttempts = 1000);
    Tile* getEmptyTile(CharacterManager* characterManager = nullptr);
    vector<Tile*> getAffectedTiles(Tile* centerTile);
};
