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
    if (x < 0 || x > WIDTH*2 || y < 0 || y > HEIGHT*2) return nullptr;
    return grid[y][x];
}

Tile* Map::getTile(int x, int y) const {
    if (x < 0 || x > WIDTH*2 || y < 0 || y > HEIGHT*2) return nullptr;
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

Tile* Map::getEmptyTile(CharacterManager* characterManager) {
    int maxX = getGridWidth();
    int maxY = getGridHeight();
    if (maxX <= 0 || maxY <= 0) return nullptr;

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> distX(0, maxX - 1);
    uniform_int_distribution<> distY(0, maxY - 1);

    // Try up to 100 random attempts
    for (int attempt = 0; attempt < 100; ++attempt) {
        int x = distX(gen);
        int y = distY(gen);
        Tile* t = getTile(x, y);
        if (!t) continue;
        if (t->isBlocked()) continue;
        if (t->getGroundItem() != nullptr) continue;
        if (characterManager && characterManager->getCharacterAt(x, y) != nullptr) continue;
        return t;
    }

    // Fallback: linear scan
    for (int y = 0; y < maxY; ++y) {
        for (int x = 0; x < maxX; ++x) {
            Tile* t = getTile(x, y);
            if (!t) continue;
            if (t->isBlocked()) continue;
            if (t->getGroundItem() != nullptr) continue;
            if (characterManager && characterManager->getCharacterAt(x, y) != nullptr) continue;
            return t;
        }
    }

    return nullptr;
}

void Map::draw() const {
    for (const auto& row : grid) {
        for (const auto& tile : row) {
            tile->render();
        }
        cout << endl;
    }
}

vector<Tile*> Map::getTiles(Tile* centerTile) {
    vector<Tile*> tiles;
    if (!centerTile) return tiles;

    Item* item = centerTile->getGroundItem();
    if (!item) return tiles;

    int cx = centerTile->getX();
    int cy = centerTile->getY();

    if (item->getType() == ItemType::BOMB) {
        const int dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        for (auto& d : dirs) {
            for (int step = 1; step <= BOMB_RANGE; ++step) {
                int nx = cx + d[0] * step;
                int ny = cy + d[1] * step;
                if (nx < 0 || ny < 0 || nx >= getGridWidth() || ny >= getGridHeight()) break;
                Tile* tile = getTile(nx, ny);
                if (!tile) break;
                if (tile->isBlocked()) break; // stop in this direction at wall/box
                tiles.push_back(tile);
            }
        }
    } else if (item->getType() == ItemType::DART) {
        // TODO: Add dart-specific logic here if needed
    }

    return tiles;
}