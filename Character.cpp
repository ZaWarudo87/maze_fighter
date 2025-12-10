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
        // Fire cannot be stored; stepping on it kills the character
        if (item->getType() == ItemType::FIRE) {
            lives = false;
            item->markDepleted();
            return;
        } else if (item->getType() == ItemType::BOMB && item->isActive()){
            return;
        }

        item->setPosition(-1, -1); // remove from map
        item->setowner(this->id);
        if (item->getType() == ItemType::GEM) {
            gemCount++;
        }
        else { inventory.push_back(item); }
    }
}

Item* Character::getItem(){
    if (selectedItemIndex >= inventory.size()) return nullptr;
    return inventory[selectedItemIndex];
}

void Character::useItem(Tile* tile, int tick, vector<Tile*> affected) {
    Item* item = getItem();
    auto it = inventory.begin() + selectedItemIndex;
    inventory.erase(it);

    item->beUsed(*this, tick, affected);
    tile->setGroundItem(item);
    
}

void Character::selectItem(int i) {
    selectedItemIndex = i;
}

void Character::dumpItem(Tile* tile) {

    Item* item = getItem();
    tile->setGroundItem(item);
    item->beDumpped(x, y);
    auto it = inventory.begin() + selectedItemIndex;
    inventory.erase(it);
}