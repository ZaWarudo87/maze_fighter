#include "Item.h"
#include "Tile.h"

Item::Item(Tile* tile) : ownerID(-1) {
	if (tile) {
		x = tile->getX();
		y = tile->getY();
	}
}

void Item::use(Character& user) {
	// default behaviour: mark depleted
	depleted = true;
}