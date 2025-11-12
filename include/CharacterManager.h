#pragma once
#include <vector>
#include "Character.h"
#include "Map.h"
#include "ItemManager.h"

using namespace std;

class CharacterManager {
private:
    vector<Character*> characters;

public:
    ~CharacterManager();

    void addCharacter(Character* c);
    void removeCharacter(Character* c);
    void clearAll();

    void updateAll(Map& map, ItemManager& items, int tick);
    void renderAll() const;

    Character* getCharacterAt(int x, int y);
    const std::vector<Character*>& getAll() const { return characters; }
};
