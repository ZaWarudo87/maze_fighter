#pragma once
#include <iostream>
#include "RenderConfig.h"
#include "Character.h"

using namespace std;

class Bot : public Character {
public:
    Bot(int id, string name) : Character(id, name) {
        x = rand() % 20;
        y = rand() % 10;
        lives = true;
    }
    void update(Tile* t, int tick) override; // 可加入簡單 AI 移動
    void render() const override {
        // Column is base position (1-indexed for cursor) + x * TILE_WIDTH
        int col = 1 + x * TILE_WIDTH;
        int row = MAP_TOP + y;
        // Render bot as 'B' followed by space to fill TILE_WIDTH=2
        if (lives)
            cout << "\033[" << row << ";" << col << "HB " << flush;
        else cout << "\033[" << row << ";" << col << "H  " << flush;
    }
};
