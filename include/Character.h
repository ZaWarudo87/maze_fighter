#pragma once
#include <vector>
#include "Item.h"

using namespace std;

enum class Dir { UP, DOWN, LEFT, RIGHT };
const int MAX_INVENTORY = 5;
const int RESPAWN_SECONDS = 3; // n 秒復活 (可調)

class Character {
protected:
    int x, y;
    int id;
    string name;
    int lives;
    bool stunned;
    Dir facing;
    vector<Item*> inventory;
    int selectedItemIndex = 0;
    int respawnTick = -1;

public:
    Character(int id, string name) : id(id), name(name){}
    Character(int x, int y, int lives = 1, int id)
        : x(x), y(y), lives(lives), stunned(false), id(id),
        facing(Dir::DOWN), selectedItemIndex(0) {}

    virtual ~Character() = default;
  
    int getX() const { return x; }
    int getY() const { return y; }
    int getId() const { return id; }
    int getLives() const { return lives; }
    bool isStunned() const { return stunned; }

    void setStunned(bool val) { stunned = val; }
    void loseLife() { if (lives > 0) lives--; }

    virtual void move(Dir d);
    void pickItem(Item* item);
    void useItem();

    virtual void update(int tick) = 0;
    virtual void render() const = 0;
    void selectNextItem();
};

