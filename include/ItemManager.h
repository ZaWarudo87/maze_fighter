#pragma once
#include <vector>
#include "Item.h"

using namespace std;

enum class ItemType { GEM, BOMB, DART };

class Map;
class Character;

class ItemManager {
private:
    vector<Item*> activeItems;

public:
    ItemManager();
    ~ItemManager();

    void makeItem(ItemType type, vector<Tile*> tiles);
    void addItem(Item* item);
    void removeItem(Item* item);
    void clearAll();

    void updateAll(Map& map, vector<Character*>& chars, int tick);
    void renderAll() const;

    Item* getItemAt(int x, int y);
};
