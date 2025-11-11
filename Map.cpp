#include "Map.h"
#include "Maze.h"

using namespace std;



Map::Map() : width(WIDTH), height(HEIGHT) {
    grid.resize(HEIGHT*2, vector<shared_ptr<Tile>>(WIDTH*2, nullptr));
    generate();
}
void Map::generate() {
    auto maze_layout = MakeMap();
    for (int y = 0; y < HEIGHT*2; ++y) {
        for (int x = 0; x < WIDTH*2; ++x) {
            if (maze_layout[y][x]) {
                grid[y][x] = make_shared<Tile>(x, y, true, '#');
            } else {
                grid[y][x] = make_shared<Tile>(x, y, false, ' ');
            }
        }
    }
    
    for (int i = 0; i < 5; ++i) {
        int rx = rand() % (WIDTH*2);
        int ry = rand() % (HEIGHT*2);
        if (!grid[ry][rx]->isBlocked()) {
            dropItem(rx, ry, ItemType::Gem);
        }
    }

}
void dropItem(int x, int y, ItemType it) {
    //在地圖上放置 Item
    grid[y][x]->groundItem = it;
    
}
bool Map::isBlocked(int x, int y) const {

}
shared_ptr<Tile> Map::getTile(int x, int y) const{
}


void Map::draw() const {

}