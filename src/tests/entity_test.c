#include "../entity.h"
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static void check_generation(void)
{
    for (int depth = 1; depth <= 50; depth++) {
        struct Map *map = map_create(depth);
        assert(map != NULL);
        int count;
        struct Entity *entities = entities_create(map, &count);
        assert(entities != NULL && count >= 4);
        int types[ENT_TYPE_COUNT] = {0};
        for (int i = 0; i < count; i++) {
            struct Entity *entity = &entities[i];
            assert(map->cells[entity->y][entity->x] == TILE_FLOOR);
            assert(entity->y != map->start_y);
            assert(entity_at(entities, count, entity->x, entity->y) == entity);
            assert(entity->hp == entity->max_hp && entity->hp > 0);
            types[entity->type]++;
            if (entity->type == ENT_TREE || entity->type == ENT_ROCK) {
                assert(entity->dodge_chance == 0);
            }
            if (entity->type == ENT_MONSTER && depth >= 6) {
                assert(entity->hp >= 32 && entity->attack >= 14 && entity->defense >= 4);
            }
        }
        for (int i = 0; i < ENT_TYPE_COUNT; i++) {
            assert(types[i] > 0);
        }
        entities_destroy(entities);
        map_destroy(map);
    }
}

int main(void)
{
    srand(6);
    check_generation();
    struct Hit hit = entity_roll_hit(5, 2, 100, 100);
    assert(hit.type == HIT_DODGED && hit.damage == 0);
    hit = entity_roll_hit(5, 2, 100, 0);
    assert(hit.type == HIT_CRITICAL && hit.damage == 8);
    hit = entity_roll_hit(5, 50, 0, 0);
    assert(hit.type == HIT_NORMAL && hit.damage == 1);

    struct Player *player = player_create("Test");
    assert(player != NULL);
    player->crit_chance = 100;
    player->dodge_chance = 100;
    char event[LINE_SIZE];
    struct Entity tree = {.type = ENT_TREE, .hp = 8, .drop_item_id = 1, .is_alive = 1};
    assert(entity_mine(player, &tree, "Дерево", event) == 1);
    assert(!tree.is_alive && player->inventory[7] == 1);
    assert(strstr(event, "критический удар") != NULL);
    tree.hp = 8;
    tree.is_alive = 1;
    assert(entity_mine(player, &tree, "Дерево", event) == 1);
    assert(!tree.is_alive && strstr(event, "Рюкзак полон!") != NULL);

    struct Entity monster = {.type = ENT_MONSTER, .hp = 16, .attack = 7, .defense = 2,
                             .crit_chance = 100, .drop_item_id = 6, .is_alive = 1};
    assert(entity_fight(player, &monster, 1, "Трофей", event) == 0);
    assert(monster.hp == 8 && player->hp == 100);
    assert(strstr(event, "промах") != NULL);
    assert(entity_fight(player, &monster, 1, "Трофей", event) == 1);
    assert(!monster.is_alive && player->gold > 0 && player->hp == 100);

    struct Entity bush = {.type = ENT_HEAL, .x = 2, .y = 3, .is_alive = 1};
    player->hp = 99;
    player->stamina = 49;
    entity_collect_healing(player, &bush, event);
    assert(!bush.is_alive && player->x == 2 && player->y == 3);
    assert(player->hp == 100 && player->stamina == 50);
    player_destroy(player);
    return 0;
}
