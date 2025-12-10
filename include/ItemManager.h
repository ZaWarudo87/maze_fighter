#pragma once
#include <vector>
#include "Item.h"

#include "Map.h"

using namespace std;



class Map;
class Character;

class ItemManager {
private:
    vector<Item*> activeItems;
    struct pending {
        ItemType type;
        int dueTick;
        int x;
        int y;
    };
    vector<pending> waitingItem;

public:
    ItemManager();
    ~ItemManager();

    void makeItem(ItemType type, vector<Tile*> tiles, int currentTick = 0);
    void addItem(Item* item);
    void removeItem(Item* item);
    void clearAll();

    vector<Tile*> updateAll(Map& map, int tick);
    void renderAll() const;

    Item* getItemAt(int x, int y);
};
