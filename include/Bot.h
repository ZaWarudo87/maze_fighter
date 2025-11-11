#pragma once
#include <iostream>
#include "Character.h"

using namespace std;

class Bot : public Character {
public:
    Bot(int x, int y) : Character(x, y) {}
    void update(int tick) override; // 可加入簡單 AI 移動
    void render() const override {
        cout << "\033[" << y+1 << ";" << x+1 << "H" << "🤖";
    }
};
