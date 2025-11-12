#include "Map.h"


using namespace std;

Map::Map() : width(WIDTH), height(HEIGHT) {
    grid.resize(HEIGHT*2, vector<Tile*>(WIDTH*2, nullptr));
    generate();
}

void Map::generate() {
    auto maze_layout = MakeMap();
    for (int y = 0; y < HEIGHT*2; ++y) {
        for (int x = 0; x < WIDTH*2; ++x) {
            if (maze_layout[y][x]) {
                grid[y][x] = new Tile(x, y, true, TileStat::Wall);
            } else {
                grid[y][x] = new Tile(x, y, false, TileStat::Empty);
            }
        }
    }
}

void Map::dropItem(Tile* grid, Item* item) {
    grid->setGroundItem(item);
}

Tile* Map::getTile(int x, int y) {
    return grid[y][x];
}

void Map::draw() const {

}