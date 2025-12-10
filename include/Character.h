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
const int RESPAWN_SECONDS = 3; // n 秒復活 (可調)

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
    void setFacing(char dir) { 
        switch(dir)
        {
            case 'w': case 'W': facing = 'w'; break;
            case 's': case 'S': facing = 's'; break;
            case 'a': case 'A': facing = 'a'; break;
            case 'd': case 'D': facing = 'd'; break;
            default: break;
        }
     }
    void setStunned(bool val) { stunned = val; }

    virtual void move(char dir);
    void pickItem(Item* item);
    void dumpItem(Tile* tile);
    void useItem(Tile* tile, int tick, vector<Tile*> affected);

    virtual void update(Tile* tile, int tick) {
        // 如果所在位置有火焰，則失去生命
        if (lives) {
            // 活著才檢查火焰
            // 這裡假設有一個函式 getTileAt(x, y) 可以取得角色所在的 Tile
            // 並且 Tile 有一個方法 getGroundItem() 可以取得地上的物品
            Item* item = tile ? tile->getGroundItem() : nullptr;
            if (item && item->getType() == ItemType::FIRE) {
                lives = 0;
            }
        } 
    }
    virtual void render() const = 0;
    void selectItem(int i);
};

