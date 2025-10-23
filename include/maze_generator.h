#ifndef MAZE_GENERATOR_H
#define MAZE_GENERATOR_H

#include "game_constants.h"
#include <vector>

class MazeGenerator {
public:
    MazeGenerator(int width, int height);
    void generate();
    char getTile(int x, int y) const;
    void setTile(int x, int y, char tile);
    void placeGems(int count);
    void placeItems();
    std::vector<std::pair<int, int>> getSpawnPoints() const;
    
private:
    int width;
    int height;
    std::vector<std::vector<char>> map;
    
    void generateMaze();
    void carvePath(int x, int y);
    bool isValid(int x, int y) const;
    int countAdjacentWalls(int x, int y) const;
};

#endif
