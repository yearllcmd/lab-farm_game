#ifndef ENTITY_H
#define ENTITY_H

#include "map.h"
#include "player.h"

enum EntityType {
    ENT_TREE, ENT_ROCK, ENT_HEAL, ENT_MONSTER, ENT_TYPE_COUNT
};

struct Entity {
    enum EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack, defense;
    int crit_chance, dodge_chance;
    int drop_item_id;
    int is_alive;
};

enum HitType {
    HIT_NORMAL, HIT_DODGED, HIT_CRITICAL
};

struct Hit {
    enum HitType type;
    int damage;
};

struct Hit entity_roll_hit(int attack, int defense, int crit_chance, int dodge_chance);
struct Entity *entities_create(struct Map *map, int *count);
struct Entity *entity_at(struct Entity entities[], int count, int x, int y);
void entities_destroy(struct Entity entities[]);
int entity_mine(struct Player *player, struct Entity *entity,
                const char item_name[], char event[LINE_SIZE]);
void entity_collect_healing(struct Player *player, struct Entity *entity,
                            char event[LINE_SIZE]);
int entity_fight(struct Player *player, struct Entity *monster, int depth,
                 const char trophy_name[], char event[LINE_SIZE]);

#endif
