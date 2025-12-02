#include "Map.h"
#include "CharacterManager.h"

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

Tile* Map::getTile(int x, int y) const {
    return grid[y][x];
}

vector<Tile*> Map::getEmptyTiles(int num, CharacterManager* characterManager, int maxAttempts) {
        vector<Tile*> result;
        if (num <= 0) return result;

        int maxX = width * 2;
        int maxY = height * 2;

        random_device rd;
        static mt19937 gen(rd());
        uniform_int_distribution<> distX(0, maxX - 1);
        uniform_int_distribution<> distY(0, maxY - 1);

        while ((int)result.size() < num) {
            bool found = false;
            for (int i = 0; i < maxAttempts && (int)result.size() < num; ++i) {
                int x = distX(gen);
                int y = distY(gen);
                Tile* t = getTile(x, y);
                if (!t) continue;
                if (t->isBlocked()) continue;
                if (t->getGroundItem() != nullptr) continue;
                if (characterManager && characterManager->getCharacterAt(x, y) != nullptr) continue;
                if (find(result.begin(), result.end(), t) != result.end()) continue;
                result.push_back(t);
                found = true;
            }

            if (!found) {
                // fallback linear scan
                for (int yy = 0; yy < maxY && (int)result.size() < num; ++yy) {
                    for (int xx = 0; xx < maxX && (int)result.size() < num; ++xx) {
                        Tile* t = getTile(xx, yy);
                        if (!t) continue;
                        if (t->isBlocked()) continue;
                        if (t->getGroundItem() != nullptr) continue;
                        if (characterManager && characterManager->getCharacterAt(xx, yy) != nullptr) continue;
                        if (find(result.begin(), result.end(), t) != result.end()) continue;
                        result.push_back(t);
                    }
                }
                break;
            }
        }

        return result;
    }

void Map::draw() const {
    for (const auto& row : grid) {
        for (const auto& tile : row) {
            tile->render();
        }
        cout << endl;
    }
}