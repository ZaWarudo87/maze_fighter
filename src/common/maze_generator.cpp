#include "maze_generator.h"
#include <cstdlib>
#include <ctime>
#include <algorithm>

MazeGenerator::MazeGenerator(int w, int h) : width(w), height(h) {
    map.resize(height, std::vector<char>(width, TILE_WALL));
}

void MazeGenerator::generate() {
    // Initialize random seed
    srand(time(NULL));
    
    // Generate maze using recursive backtracking
    generateMaze();
    
    // Create spawn points in corners
    int margin = 2;
    setTile(margin, margin, TILE_SPAWN);
    setTile(width - margin - 1, margin, TILE_SPAWN);
    setTile(margin, height - margin - 1, TILE_SPAWN);
    setTile(width - margin - 1, height - margin - 1, TILE_SPAWN);
    
    // Place gems
    placeGems(GEMS_TO_WIN * MAX_PLAYERS);
    
    // Place initial items
    placeItems();
}

void MazeGenerator::generateMaze() {
    // Start from center and carve paths
    carvePath(width / 2, height / 2);
    
    // Add some random openings
    for (int i = 0; i < (width * height) / 20; i++) {
        int x = rand() % (width - 2) + 1;
        int y = rand() % (height - 2) + 1;
        if (countAdjacentWalls(x, y) >= 2) {
            setTile(x, y, TILE_EMPTY);
        }
    }
}

void MazeGenerator::carvePath(int x, int y) {
    if (!isValid(x, y) || map[y][x] != TILE_WALL) return;
    
    map[y][x] = TILE_EMPTY;
    
    // Random directions
    int dirs[4][2] = {{0, -2}, {0, 2}, {-2, 0}, {2, 0}};
    for (int i = 0; i < 4; i++) {
        int j = rand() % 4;
        std::swap(dirs[i], dirs[j]);
    }
    
    for (int i = 0; i < 4; i++) {
        int nx = x + dirs[i][0];
        int ny = y + dirs[i][1];
        
        if (isValid(nx, ny) && map[ny][nx] == TILE_WALL) {
            // Carve wall between
            map[y + dirs[i][1] / 2][x + dirs[i][0] / 2] = TILE_EMPTY;
            carvePath(nx, ny);
        }
    }
}

bool MazeGenerator::isValid(int x, int y) const {
    return x > 0 && x < width - 1 && y > 0 && y < height - 1;
}

int MazeGenerator::countAdjacentWalls(int x, int y) const {
    int count = 0;
    int dirs[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    for (int i = 0; i < 4; i++) {
        int nx = x + dirs[i][0];
        int ny = y + dirs[i][1];
        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
            if (map[ny][nx] == TILE_WALL) count++;
        }
    }
    return count;
}

char MazeGenerator::getTile(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) return TILE_WALL;
    return map[y][x];
}

void MazeGenerator::setTile(int x, int y, char tile) {
    if (x >= 0 && x < width && y >= 0 && y < height) {
        map[y][x] = tile;
    }
}

void MazeGenerator::placeGems(int count) {
    int placed = 0;
    while (placed < count) {
        int x = rand() % width;
        int y = rand() % height;
        if (getTile(x, y) == TILE_EMPTY) {
            setTile(x, y, TILE_GEM);
            placed++;
        }
    }
}

void MazeGenerator::placeItems() {
    // Place some bombs
    for (int i = 0; i < 5; i++) {
        int x = rand() % width;
        int y = rand() % height;
        if (getTile(x, y) == TILE_EMPTY) {
            setTile(x, y, TILE_BOMB_ITEM);
        }
    }
    
    // Place some darts
    for (int i = 0; i < 5; i++) {
        int x = rand() % width;
        int y = rand() % height;
        if (getTile(x, y) == TILE_EMPTY) {
            setTile(x, y, TILE_DART_ITEM);
        }
    }
}

std::vector<std::pair<int, int>> MazeGenerator::getSpawnPoints() const {
    std::vector<std::pair<int, int>> spawns;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (map[y][x] == TILE_SPAWN) {
                spawns.push_back({x, y});
            }
        }
    }
    return spawns;
}
