#pragma once
#include <iostream>
#include <string>
#include "Map.h"
#include "CharacterManager.h"
#include "RenderConfig.h"
#include "Character.h"
#include "Item.h"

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

    void drawTileAt(const Map& map, Tile* t) const {
        int x = t->getX();
        int y = t->getY();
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

    void drawTileAt(const Map& map, const vector<Tile*>& tiles) const {
        for (auto t: tiles) { drawTileAt(map, t); }
    }


    // Draw HUD: four lines of player info and a Time field placed to the right
    void drawHUD(const CharacterManager& cm, const Map& map, int elapsedSeconds) const {
        const auto& chars = cm.getAll();

        // Print each character on its own line to match sample layout
        for (int i = 0; i < 4; ++i) {
            int line = 1 + i; // start at row 1
            cout << "\033[" << line << ";1H";
            string entry = "";
            if (i < (int)chars.size()) {
                // format: (id) Name：N Gem
                entry = "(" + to_string(chars[i]->getId()) + ") " + chars[i]->getName() + "：" + to_string(chars[i]->getGemCount()) + " Gem, Live: " + to_string(chars[i]->getLives());
            }
            cout << entry;
            cout << "\033[K"; // clear remainder of the line
        }

        // Place Time to the right of the map on row 2 (same row as player 2 in sample)
        int timeRow = 2;
        int timeCol = map.getGridWidth() * TILE_WIDTH + 5; // a few columns right of the map
        if (timeCol < 15) timeCol = 15; // ensure a minimum spacing
        cout << "\033[" << timeRow << ";" << timeCol << "H";
        cout << "Time: " << elapsedSeconds;
        cout << "\033[K";

        cout << flush;
    }

    // Draw footer: display controls, bag with selected item indicator, and selection hints
    void drawFooter(const Map& map, const Character* localPlayer) const {
        int footerRow = MAP_TOP + map.getGridHeight() + 1;
        int footerRow2 = footerRow + 1;

        // Left controls line
        cout << "\033[" << footerRow << ";1H";
        cout << "Move: WASD | Exit: ESC | Select: NUM";
        // Print bag info to the right of the map area
        int bagCol = map.getGridWidth() * TILE_WIDTH + 5;
        if (bagCol < 30) bagCol = 30;
        cout << "\033[" << footerRow << ";" << bagCol << "H";
        cout << "My bag ";
        
        // Display inventory items (up to 5 slots)
        const auto& inv = localPlayer->getInventory();
        for (int i = 0; i < 5; ++i) {
            cout << "|";
            if (i < (int)inv.size()) {
                cout << inv[i]->getSymbol();
            } else {
                cout << " ";
            }
        }
        cout << "|";
        cout << "\033[K";

        // Selection help line below
        cout << "\033[" << footerRow2 << ";" << bagCol << "H";
        cout << "select  ";
        int selectedIdx = localPlayer->getSelectedItemIndex();
        for (int i = 1; i <= 5; ++i) {
            if (i == selectedIdx + 1) {
                cout << "^ ";
            } else {
                cout << to_string(i) << " ";
            }
        }
        cout << "\033[K" << flush;
    }

};