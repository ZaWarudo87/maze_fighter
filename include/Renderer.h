#pragma once
#include <iostream>
#include <string>
#include "Map.h"
#include "CharacterManager.h"
#include "RenderConfig.h"

class Renderer {
public:
    // Hide cursor (ANSI escape code)
    void hideCursor() const {
        cout << "\033[?25l" << flush;
    }
    
    // Show cursor (ANSI escape code)
    void showCursor() const {
        cout << "\033[?25h" << flush;
    }
    
    void clear() const {
        cout << "\033[2J\033[1;1H"; // 清空螢幕並移到左上角
    }
    // Draw the map inside a bordered box. The top of the map is at row MAP_TOP.
    void drawMap(const Map& map) const {
        int maxY = map.getGridHeight();
        int maxX = map.getGridWidth();

        int innerWidth = maxX * TILE_WIDTH; // characters inside the box

        // Draw map content starting at MAP_TOP with no surrounding borders
        for (int y = 0; y < maxY; ++y) {
            int row = MAP_TOP + y;
            cout << "\033[" << row << ";1H";
            for (int x = 0; x < maxX; ++x) {
                Tile* t = map.getTile(x, y);
                if (!t) {
                    cout << string(TILE_WIDTH, ' ');
                    continue;
                }
                if (t->getStat() == TileStat::Wall) {
                    // coffee background for TILE_WIDTH chars
                    cout << "\033[48;5;94m" <<string(TILE_WIDTH, ' ') << "\033[0m";
                } else {
                    cout << string(TILE_WIDTH, ' ');
                }
            }
        }

        cout << flush;
    }

    // Redraw a single tile at map coordinates (x,y). This will draw background and any ground item.
    void drawTileAt(const Map& map, int x, int y) const {
        Tile* t = map.getTile(x, y);
        if (!t) return;
        int row = MAP_TOP + y;
        int col = x * TILE_WIDTH + 1;
        cout << "\033[" << row << ";" << col << "H";
        // draw background
        if (t->getStat() == TileStat::Wall) {
            cout << "\033[48;5;94m" << string(TILE_WIDTH, ' ') << "\033[0m";
        } else {
            cout << string(TILE_WIDTH, ' ');
        }
        // if item present, draw it over the background
        Item* it = t->getGroundItem();
        if (it) {
            cout << "\033[" << row << ";" << col << "H" << it->getColor() << it->getSymbol() << ' ' << "\033[0m";
        }
        cout << flush;
    }

    // Draw HUD: two lines of player info, a Time line, then leave space for the box
    void drawHUD(const CharacterManager& cm, const Map& map, int elapsedSeconds) const {
        const auto& chars = cm.getAll();
        // Line 1: players 0 & 1
        cout << "\033[1;1H";
        string left = "";
        if (chars.size() > 0) {
            left = to_string(chars[0]->getId()) + ". " + chars[0]->getName() + "：" + to_string(chars[0]->getInventoryCount()) + " Gem";
        }
        string right = "";
        if (chars.size() > 1) {
            right = to_string(chars[1]->getId()) + ". " + chars[1]->getName() + "：" + to_string(chars[1]->getInventoryCount()) + " Gem";
        }
        cout << left;
        if (!right.empty()) cout << "  " << right;
        cout << "\033[K";

        // Line 2: players 2 & 3
        cout << "\033[2;1H";
        left = right = "";
        if (chars.size() > 2) {
            left = to_string(chars[2]->getId()) + ". " + chars[2]->getName() + "：" + to_string(chars[2]->getInventoryCount()) + " Gem";
        }
        if (chars.size() > 3) {
            right = to_string(chars[3]->getId()) + ". " + chars[3]->getName() + "：" + to_string(chars[3]->getInventoryCount()) + " Gem";
        }
        cout << left;
        if (!right.empty()) cout << "  " << right;
        cout << "\033[K";

        // Line 3: Time
        cout << "\033[3;1H";
        cout << "Time: " << elapsedSeconds;
        cout << "\033[K";

        cout << flush;
    }

    // Draw footer: display controls and exit instructions below the map
    void drawFooter(const Map& map) const {
        int footerRow = MAP_TOP + map.getGridHeight() + 1;
        cout << "\033[" << footerRow << ";1H";
        cout << "Move: WASD or Arrow Keys | Exit: ESC";
        cout << "\033[K" << flush;
    }
};