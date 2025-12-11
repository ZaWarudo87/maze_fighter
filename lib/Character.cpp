#include "Character.h"
#include "Item.h"

void Character::move(char dir) {
    switch (dir) {
        case 'w': case 'W':
            y = (y > 0) ? y - 1 : y; 
            facing = 'w'; break;
        case 's': case 'S':
            y = y + 1; 
            facing = 's'; 
            break;
        case 'a': case 'A': 
            x = (x > 0) ? x - 1 : x;
            facing = 'a'; 
            break;
        case 'd': case 'D':
            x = x + 1; facing = 'd';
            break;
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
        } else if (item->getType() == ItemType::DART && item->isActive()){
            this->setStunned(true);
            item->setActive(false);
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
    inventory[selectedItemIndex]->setfacing(facing);
    return inventory[selectedItemIndex];
}

void Character::useItem(Item* item, int tick, vector<Tile*> affected) {
    
    auto it = inventory.begin() + selectedItemIndex;
    inventory.erase(it);

    item->beUsed(*this, tick, affected);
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