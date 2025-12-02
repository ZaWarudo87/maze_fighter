#include "Tile.h"
#include <iostream>

void Tile::render() const {
	// default: print symbol
	std::cout << getSymbol();
}

