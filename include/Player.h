#pragma once
#include "Character.h"
#include <iostream>

class Player : public Character {
public:
    Player(int x, int y) : Character(x, y) {
        name = "Player_" + to_string(id);
    }
    Player(int x, int y, int id) : Character(x, y, 1, id) {
        name = "Player_" + to_string(id);
    }
    
    void handleInput(char key);

    void render() const override {
        // Column is base position (1-indexed for cursor) + x * TILE_WIDTH
        
        int col = 1 + x * TILE_WIDTH;
        int row = MAP_TOP + y;
        char f = (facing == 'w') ? '^' 
                : (facing == 's') ? 'v'
                : (facing == 'a') ? '<'
                : (facing == 'd') ? '>' : facing;

        // Render player as 'P' followed by space to fill TILE_WIDTH=2
        if (!lives) 
            cout << "\033[" << row << ";" << col << "H" << "  " << flush;
        else{
            cout << "\033[" << row << ";" << col << "H" << f << " " << flush;
        }
            //cout << "\033[" << row << ";" << col << "HP " << flush;
    }
};