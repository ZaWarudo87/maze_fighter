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

    // 重複呼叫 getEmptyTile 來收集多個空 tile
    for (int i = 0; i < num; ++i) {
        Tile* t = getEmptyTile(characterManager);
        if (!t) break;  // 找不到空 tile，停止
        result.push_back(t);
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

vector<Tile*> Map::getAffectedTiles(Tile* centerTile) {
    vector<Tile*> tiles;
    //tiles.push_back(centerTile);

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
        // 計算 DART 沿著 facing 方向的完整飛行路線
        char facing = item->getfacing();
        tiles.push_back(centerTile); // include starting tile
        
        int dx = (facing == 'a') ? -1 : (facing == 'd') ? 1 : 0;
        int dy = (facing == 'w') ? -1 : (facing == 's') ? 1 : 0;
        
        // 沿著方向掃描到 DART_RANGE 或遇到障礙
        for (int step = 1; step <= DART_RANGE; ++step) {
            int nx = cx + dx * step;
            int ny = cy + dy * step;
            if (nx < 0 || ny < 0 || nx >= getGridWidth() || ny >= getGridHeight()) break;
            Tile* tile = getTile(nx, ny);
            if (!tile) break;
            if (tile->isBlocked()) break; // stop at wall/box
            tiles.push_back(tile);
        }


    }

    return tiles;
}