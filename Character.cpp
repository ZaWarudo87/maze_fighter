#include "Character.h"
#include "Item.h"

void Character::move(char dir) {
    switch (dir) {
        case 'w': case 'W': y = (y > 0) ? y - 1 : y; break;
        case 's': case 'S': y = y + 1; break;
        case 'a': case 'A': x = (x > 0) ? x - 1 : x; break;
        case 'd': case 'D': x = x + 1; break;
        default: return;
    }
}

void Character::pickItem(Item* item) {
    if (!item) return;
    if ((int)inventory.size() < MAX_INVENTORY) {
        item->setPosition(-1, -1); // remove from map
        item->setowner(this->id);
        if (item->getType() == ItemType::GEM) {
            gemCount++;
        }
        else { inventory.push_back(item); }
    }
}

void Character::useItem(Tile* tile) {
    if (inventory.empty()) return;
    // default: remove first item
    inventory.erase(inventory.begin());
}

void Character::selectItem(int i) {
    selectedItemIndex = i;
}

void Character::dumpItem(Tile* tile) {

    if (selectedItemIndex >= inventory.size()) return;
    Item* item = inventory[selectedItemIndex];
    tile->setGroundItem(item);
    item->beDumpped(x, y);
    auto it = inventory.begin() + selectedItemIndex;
    inventory.erase(it);
}