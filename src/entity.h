#ifndef ENTITY_H
#define ENTITY_H

#include "map.h"

enum EntityType {
    ENT_TREE, ENT_ROCK, ENT_HEAL, ENT_MONSTER, ENT_TYPE_COUNT
};

struct Entity {
    enum EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack, defense;
    int drop_item_id;
    int is_alive;
};

struct Entity *entities_create(struct Map *map, int *count);
struct Entity *entity_at(struct Entity entities[], int count, int x, int y);
void entities_destroy(struct Entity entities[]);

#endif
