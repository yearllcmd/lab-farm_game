#include "entity.h"
#include <stdio.h>
#include <stdlib.h>

#define PERCENT 100
#define GROWTH_PERCENT 20
#define CELLS_PER_ENTITY 5
#define FIRST_FLOOR 1
#define TREE_HP 8
#define ROCK_HP 12
#define MONSTER_HP 16
#define MONSTER_ATTACK 7
#define MONSTER_DEFENSE 2
#define WOOD_ID 1
#define STONE_ID 2
#define TROPHY_ID 6
#define HEAL_HP 15
#define HEAL_STAMINA 10
#define MONSTER_REWARD 8
#define TROPHY_CHANCE 35
#define MONSTER_CRIT_CHANCE 15
#define MONSTER_DODGE_CHANCE 10
#define CRIT_MULTIPLIER 2

static int scale_stat(int base, int depth)
{
    return base + base * (depth - FIRST_FLOOR) * GROWTH_PERCENT / PERCENT;
}

static void init_entity(struct Entity *entity, enum EntityType type, int depth)
{
    entity->type = type;
    entity->is_alive = 1;
    switch (type) {
    case ENT_TREE:
        entity->symbol = TILE_TREE;
        entity->hp = scale_stat(TREE_HP, depth);
        entity->drop_item_id = WOOD_ID;
        break;
    case ENT_ROCK:
        entity->symbol = TILE_ROCK;
        entity->hp = scale_stat(ROCK_HP, depth);
        entity->drop_item_id = STONE_ID;
        break;
    case ENT_HEAL:
        entity->symbol = '+';
        entity->hp = 1;
        break;
    case ENT_MONSTER:
        entity->symbol = 'M';
        entity->hp = scale_stat(MONSTER_HP, depth);
        entity->attack = scale_stat(MONSTER_ATTACK, depth);
        entity->defense = scale_stat(MONSTER_DEFENSE, depth);
        entity->crit_chance = MONSTER_CRIT_CHANCE;
        entity->dodge_chance = MONSTER_DODGE_CHANCE;
        entity->drop_item_id = TROPHY_ID;
        break;
    default:
        break;
    }
    entity->max_hp = entity->hp;
}

static int collect_positions(struct Map *map, struct Entity entities[])
{
    int count = 0;
    // Эти три места есть даже на карте 5x5. Оставляем их для объектов.
    map->cells[2][1] = TILE_FLOOR;
    map->cells[3][1] = TILE_FLOOR;
    map->cells[3][2] = TILE_FLOOR;
    for (int y = 2; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 2; x++) {
            char *tile = &map->cells[y][x];
            if (*tile == TILE_TREE || *tile == TILE_ROCK) {
                *tile = TILE_FLOOR;
            }
            if (*tile == TILE_FLOOR) {
                entities[count].x = x;
                entities[count].y = y;
                count++;
            }
        }
    }
    return count;
}

struct Entity *entities_create(struct Map *map, int *count)
{
    *count = 0;
    struct Entity *entities = calloc((size_t)map->width * (size_t)map->height, sizeof *entities);
    if (entities == NULL) {
        return NULL;
    }

    int positions = collect_positions(map, entities);
    const enum EntityType first_types[] = {ENT_TREE, ENT_ROCK, ENT_MONSTER};
    int first_count = (int)(sizeof first_types / sizeof first_types[0]);
    int wanted = positions / CELLS_PER_ENTITY;
    if (wanted < first_count) {
        wanted = first_count;
    }
    for (int i = 0; i < wanted; i++) {
        // Меняем местами кандидатов, чтобы два объекта не попали на одну клетку.
        int j = i + rand() % (positions - i);
        struct Entity temp = entities[i];
        entities[i] = entities[j];
        entities[j] = temp;
        enum EntityType type = i < first_count ? first_types[i] : (enum EntityType)(rand() % ENT_TYPE_COUNT);
        init_entity(&entities[i], type, map->depth);
    }

    // Одно лечение точно есть на каждом этаже, даже в самом маленьком.
    entities[wanted].x = map->width - 2;
    entities[wanted].y = 2 + rand() % (map->height - 4);
    init_entity(&entities[wanted], ENT_HEAL, map->depth);
    *count = wanted + 1;
    return entities;
}

struct Entity *entity_at(struct Entity entities[], int count, int x, int y)
{
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) {
            return &entities[i];
        }
    }
    return NULL;
}

void entities_destroy(struct Entity entities[])
{
    if (entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void *)entities);
        free(entities);
    }
}

struct Hit entity_roll_hit(int attack, int defense, int crit_chance, int dodge_chance)
{
    // Если цель увернулась, крит уже не проверяем.
    if (rand() % PERCENT < dodge_chance) {
        return (struct Hit){HIT_DODGED, 0};
    }

    int damage = attack - defense / 2;
    if (damage < 1) {
        damage = 1;
    }
    if (rand() % PERCENT < crit_chance) {
        return (struct Hit){HIT_CRITICAL, damage * CRIT_MULTIPLIER};
    }
    return (struct Hit){HIT_NORMAL, damage};
}

static const char *hit_note(struct Hit hit)
{
    switch (hit.type) {
    case HIT_DODGED: return " (цель уклонилась, промах)";
    case HIT_CRITICAL: return " (критический удар)";
    default: return "";
    }
}

int entity_mine(struct Player *player, struct Entity *entity,
                const char item_name[], char event[LINE_SIZE])
{
    struct Hit hit = entity_roll_hit(player->attack, entity->defense,
                                    player->crit_chance, entity->dodge_chance);
    entity->hp -= hit.damage;
    if (entity->hp > 0) {
        snprintf(event, LINE_SIZE, "%s: урон %d%s, осталось прочности %d.",
                 item_name, hit.damage, hit_note(hit), entity->hp);
        return 0;
    }

    entity->is_alive = 0;
    int stored = player_store_item(player, entity->drop_item_id);
    snprintf(event, LINE_SIZE, "%s: урон %d%s. %s", item_name, hit.damage, hit_note(hit),
             stored ? "Ресурс положен в рюкзак." : "Рюкзак полон!");
    return 1;
}

void entity_collect_healing(struct Player *player, struct Entity *entity,
                            char event[LINE_SIZE])
{
    int old_hp = player->hp;
    int old_stamina = player->stamina;
    player_recover(player, HEAL_HP, HEAL_STAMINA);
    player->x = entity->x;
    player->y = entity->y;
    entity->is_alive = 0;
    snprintf(event, LINE_SIZE, "Лечебный куст: +%d HP, +%d выносливости.",
             player->hp - old_hp, player->stamina - old_stamina);
}

int entity_fight(struct Player *player, struct Entity *monster, int depth,
                 const char trophy_name[], char event[LINE_SIZE])
{
    struct Hit dealt = entity_roll_hit(player->attack, monster->defense,
                                      player->crit_chance, monster->dodge_chance);
    monster->hp -= dealt.damage;
    if (monster->hp <= 0) {
        monster->is_alive = 0;
        int gold = MONSTER_REWARD * depth;
        player->gold += gold;
        const char *trophy = "Трофея нет.";
        if (rand() % PERCENT < TROPHY_CHANCE) {
            trophy = player_store_item(player, monster->drop_item_id) ? trophy_name : "Рюкзак полон!";
        }
        snprintf(event, LINE_SIZE, "Урон монстру: %d%s. Победа! +%d золотых. Трофей: %s",
                 dealt.damage, hit_note(dealt), gold, trophy);
        return 1;
    }

    // Монстр отвечает одним ударом, если ещё жив.
    struct Hit received = entity_roll_hit(monster->attack, player->defense,
                                          monster->crit_chance, player->dodge_chance);
    player->hp = player->hp > received.damage ? player->hp - received.damage : 0;
    snprintf(event, LINE_SIZE, "Урон монстру: %d%s, HP: %d. Урон фермеру: %d%s.",
             dealt.damage, hit_note(dealt), monster->hp, received.damage, hit_note(received));
    return 0;
}
