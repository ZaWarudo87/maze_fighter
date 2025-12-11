#pragma once
#include <vector>
#include <string>
#include "Tile.h"
using namespace std;

class Item;

enum class ActionType {
    MOVE_UP,
    MOVE_DOWN,
    MOVE_LEFT,
    MOVE_RIGHT,
    USE_ITEM,
    PLACE_BOMB,
    NONE
};

struct PlayerAction {
    int playerID;      // 之後多人要用
    ActionType type;
};

enum class Dir { UP, DOWN, LEFT, RIGHT };
const int MAX_INVENTORY = 5;
const int RESPAWN_SECONDS = 150; // n 秒解暈 (可調)

class Character {
protected:
    int x, y;
    int id;
    string name;
    int gemCount = 0;
    bool lives;
    bool stunned;
    char facing;
    vector<Item*> inventory;
    int selectedItemIndex =0;
    int respawnTick = -1;

public:
    Character(int id, string name) : id(id), name(name){}
    Character(int x, int y, int lives = 1, int id = 0)
        : x(x), y(y), lives(lives), stunned(false), id(id),
        facing('s'), selectedItemIndex(0) {
        }

    virtual ~Character() = default;
  
    int getX() const { return x; }
    int getY() const { return y; }
    int getId() const { return id; }
    int getLives() const { return lives; }
    bool isStunned() const { return stunned; }

    string getName() const { return name; }
    int getGemCount() const { return gemCount; }
    int getInventoryCount() const { return static_cast<int>(inventory.size()); }
    const vector<Item*>& getInventory() const { return inventory; }
    int getSelectedItemIndex() const { return selectedItemIndex; }
    Item* getItem();

    void setPosition(int nx, int ny) { x = nx; y = ny; }
    void setFacing(char dir) { facing = (dir < 'a') ? dir + ('a' - 'A') : dir; }
    void setStunned(bool val) { stunned = val; }

    virtual void move(char dir);
    void pickItem(Item* item);
    void dumpItem(Tile* tile);
    void useItem(Item* item, int tick, vector<Tile*> affected);

    virtual void update(Tile* tile, int tick) {
        if (lives) {
            Item* item = tile ? tile->getGroundItem() : nullptr;
            if (item && item->getType() == ItemType::FIRE) {
                lives = 0;
            } else if (item && item->getType() == ItemType::DART && item->isActive()) {
                item->setActive(false);
                // 被飛行中的飛鏢擊中，進入曈眩狀態
                if (!stunned) {
                    stunned = true;
                    respawnTick = 0;
                }
            }
        } 
        // 曈眩計數器
        if (stunned) {
            respawnTick++;
            if (respawnTick >= RESPAWN_SECONDS) {
                stunned = false;
                respawnTick = -1;
            }
        }
    }
    virtual void render() const = 0;
    void selectItem(int i);
};
