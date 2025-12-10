#include "Bot.h"

void Bot::update(Tile* tile, int tick) {
    // Call parent update to check for fire damage
    Character::update(tile, tick);
    
    // simple placeholder: do nothing for now
}
