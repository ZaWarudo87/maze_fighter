#include "Item.h"
#include "Tile.h"

Item::Item(Tile* tile) : ownerID(-1) {
	if (tile) {
		x = tile->getX();
		y = tile->getY();
	}
}

Item::Item(Tile* tile, ItemType t) : ownerID(-1) {
	if (tile) {
		x = tile->getX();
		y = tile->getY();
		type = t;
	}
}

void Item::beUsed(Character& user, int tick, vector<Tile*> affected) {
	// default behaviour: mark depleted
}

vector<Item*> Item::update(int currentTick){
	return {};
}

void Item::beDumpped(int x_c, int y_c){
	ownerID = -1;
	x = x_c;
	y = y_c;
}