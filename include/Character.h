#pragma once
#include <vector>
#include <memory>
#include "Item.h"

using namespace std;

enum class Dir { UP, DOWN, LEFT, RIGHT };
const int MAX_INVENTORY = 5;
const int RESPAWN_SECONDS = 3; // n 秒復活 (可調)

class Character {
protected:
    int x, y;
    int id;
    int lives;
    bool stunned;
    Dir facing;
    vector<std::shared_ptr<Item>> inventory;
    int selectedItemIndex = 0;
    int respawnTick = -1;

public:
    Character(int x, int y, int lives = 3)
        : x(x), y(y), lives(lives), stunned(false),
        facing(Dir::DOWN), selectedItemIndex(0) {}

    virtual ~Character() = default;

    int getId() const { return id; }
    int getX() const { return x; }
    int getY() const { return y; }
    int getLives() const { return lives; }
    bool isStunned() const { return stunned; }
    void setStunned(bool val) { stunned = val; }
    void loseLife() { if (lives > 0) lives--; }
    void setRespawnTick(int tick) { respawnTick = tick; }
    int getRespawnTick() const { return respawnTick; }

    virtual void move(Dir d);
    virtual void update(int tick) = 0;
    virtual void render() const = 0;

    void pickItem(std::shared_ptr<Item> item);
    void useItem();
    void selectNextItem();
};

