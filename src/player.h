#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

#define INVENTORY_SIZE 10
#define EMPTY 0

enum EquipmentSlot {
    EQUIP_HEAD, EQUIP_BODY, EQUIP_FEET, EQUIP_COUNT
};

struct Equipment {
    const char *name;
    enum EquipmentSlot slot;
    int hp_bonus;
    int stamina_bonus;
};

struct Player {
    char name[MAX_FARMER_NAME + 1];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold;
    int attack, defense;
    int crit_chance, dodge_chance;
    int x, y;
    int inventory[INVENTORY_SIZE];
    struct Equipment equipment[EQUIP_COUNT];
};

struct Player *player_create(const char name[]);
void player_destroy(struct Player *player);
void player_restore(struct Player *player);
void player_spend_stamina(struct Player *player, int amount);
int player_store_item(struct Player *player, int id);
void player_recover(struct Player *player, int hp, int stamina);
void player_set_equipment(struct Player *player, const struct Equipment *item);
void menu_equipment(struct Player *player);
void player_print(const struct Player *player, int day, int hour,
                  char names[][MAX_NAME_LEN]);
void menu_put_item(int inventory[], char names[][MAX_NAME_LEN]);
void menu_drop_item(int inventory[]);
void menu_clean_trash(int inventory[]);
void menu_search_item(int inventory[], char names[][MAX_NAME_LEN]);
void menu_write_diary(const char name[], int day, int hour,
                      int inventory[], char names[][MAX_NAME_LEN]);

#endif
