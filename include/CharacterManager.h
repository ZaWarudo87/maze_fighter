#pragma once
#include <vector>
#include "Character.h"
#include "Map.h"
#include "ItemManager.h"

using namespace std;

class CharacterManager {
private:
    vector<Character*> *characters;
    int localPlayerID = 0;

public:
    CharacterManager() : characters(new vector<Character*>()) {}
    ~CharacterManager();

    void Bind(CharacterManager* cm, int playerID);
    void addCharacter(Character* c);
    void removeCharacter(Character* c);
    void clearAll();

    void updateAll(int tick);
    void renderAll() const;
    bool moveCharacter(char dir);

    Character* getCharacterAt(int x, int y);
    Character* getPlayer_ID(int id);
    vector<Character*>& getAll() const { return *characters; }
};
