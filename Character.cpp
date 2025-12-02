#include "Character.h"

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
        inventory.push_back(item);
    }
}

void Character::useItem() {
    if (inventory.empty()) return;
    // default: remove first item
    inventory.erase(inventory.begin());
}

void Character::selectNextItem() {
    if (inventory.empty()) return;
    selectedItemIndex = (selectedItemIndex + 1) % inventory.size();
}
