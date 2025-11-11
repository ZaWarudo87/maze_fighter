#pragma once
#include "Character.h"
#include <iostream>

class Player : public Character {
public:
    Player(int x, int y) : Character(x, y) {}
    
    void handleInput(char key);
    void update(int tick) override {}
    void render() const override {
        std::cout << "\033[" << y+1 << ";" << x+1 << "H" << "🙂";
    }
};