#pragma once
#include <iostream>
#include "Map.h"

class Renderer {
public:
    void clear() const {
        std::cout << "\033[2J\033[1;1H"; // 清空螢幕並移到左上角
    }

    void drawMap(const Map& map) const {
        for (int y = 0; y < map.getHeight(); ++y) {
            for (int x = 0; x < map.getWidth(); ++x) {
                std::cout << map.getTile(x, y)->getSymbol();
            }
            std::cout << "\n";
        }
    }

    void drawHUD(int lives, int keys) const {
        std::cout << "\033[H"; // 移回左上
        std::cout << "Lives: " << lives << "  Keys: " << keys << "\n";
    }
};
