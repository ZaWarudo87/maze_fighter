#include "Bomb.h"
#include "Character.h"
#include <iostream>

void Bomb::use(Character& user) {
    cout << "[Bomb] 💣 placed at (" << user.getX() << "," << user.getY() << ")\n";
}

void Bomb::explode() const {
    cout << "[Bomb] 💥 Exploded with range " << range << "!\n";
}

std::vector<std::pair<int, int>> Bomb::affectedTiles() const {
        vector<pair<int, int>> tiles;
        for (int dx = -range; dx <= range; ++dx) {
            tiles.emplace_back(dx, 0);
        }
        for (int dy = -range; dy <= range; ++dy) {
            tiles.emplace_back(0, dy);
        }
        return tiles;
}