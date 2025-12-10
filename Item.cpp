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
	// 預設行為：重置 owner，讓 item 能被渲染
	ownerID = -1;
}

vector<Item*> Item::update(int currentTick){
	return {};
}

void Item::beDumpped(int x_c, int y_c){
	ownerID = -1;
	x = x_c;
	y = y_c;
}