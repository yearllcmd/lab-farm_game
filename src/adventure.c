#include "adventure.h"
#include "entity.h"
#include <stdio.h>

#define FIRST_FLOOR 1
#define STEP_COST 1
#define ACTION_COST 2
#define FLOOR_COST 5
#define FLOOR_REWARD 10

struct Floor {
    struct Map *map;
    struct Entity *entities;
    int count;
};

static void floor_destroy(struct Floor *floor)
{
    entities_destroy(floor->entities);
    map_destroy(floor->map);
}

static int floor_create(struct Floor *floor, int depth)
{
    floor->map = map_create(depth);
    if (floor->map == NULL) {
        return 0;
    }
    floor->entities = entities_create(floor->map, &floor->count);
    if (floor->entities == NULL) {
        map_destroy(floor->map);
        return 0;
    }
    return 1;
}

static void place_at_start(struct Player *player, const struct Map *map)
{
    player->x = map->start_x;
    player->y = map->start_y;
}

static void print_adventure(const struct Floor *floor, const struct Player *player,
                            const struct GameTime *clock)
{
    putchar('\n');
    const struct Map *map = floor->map;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            struct Entity *entity = entity_at(floor->entities, floor->count, x, y);
            char symbol = entity == NULL ? map->cells[y][x] : entity->symbol;
            putchar(x == player->x && y == player->y ? '@' : symbol);
        }
        putchar('\n');
    }
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | День %d, %02d:00\n",
           player->hp, player->max_hp, player->stamina, player->max_stamina,
           player->gold, map->depth, clock->day, clock->hour);
}

static void descend(struct Floor *floor, struct Player *player, struct GameTime *clock)
{
    struct Floor next = {0};
    if (!floor_create(&next, floor->map->depth + 1)) {
        puts("Не удалось создать новый этаж.");
        return;
    }

    floor_destroy(floor);
    *floor = next;
    place_at_start(player, floor->map);
    player_spend_stamina(player, FLOOR_COST);
    time_advance(clock, 1);
    player->gold += FLOOR_REWARD * floor->map->depth;
}

static void rescue(struct Player *player, struct GameTime *clock)
{
    int fee = player->gold / 2;
    player->gold -= fee;
    time_next_morning(clock);
    player_restore(player);
    printf("Обморок! Спасатели доставили фермера домой. Плата: %d золотых.\n", fee);
}

static enum Direction read_direction(enum Direction slide, int *end_of_input)
{
    if (slide != DIR_NONE) {
        puts("Лёд! Фермер скользит дальше.");
        return slide;
    }

    char line[LINE_SIZE];
    printf("W/A/S/D — шаг, Q — домой с лестницы U: ");
    int status = try_read_line(line, LINE_SIZE);
    *end_of_input = status < 0;
    return status > 0 ? parse_direction(line) : DIR_NONE;
}

static void interact(struct Player *player, struct Entity *entity,
                     int depth, char item_names[][MAX_NAME_LEN], char event[LINE_SIZE])
{
    player_spend_stamina(player, ACTION_COST);
    if (player->stamina == 0) {
        snprintf(event, LINE_SIZE, "Фермеру не хватило сил на действие.");
        return;
    }
    if (entity->type == ENT_HEAL) {
        entity_collect_healing(player, entity, event);
    } else if (entity->type == ENT_MONSTER) {
        entity_fight(player, entity, depth, item_names[entity->drop_item_id], event);
    } else {
        entity_mine(player, entity, item_names[entity->drop_item_id], event);
    }
}

void adventure_run(struct Player *player, struct GameTime *clock,
                   char item_names[][MAX_NAME_LEN])
{
    if (player->stamina == 0 || time_until_night(clock) == 0) {
        puts("Сначала отдохните. Сейчас нельзя отправиться в поход.");
        return;
    }

    struct Floor floor = {0};
    if (!floor_create(&floor, FIRST_FLOOR)) {
        puts("Не удалось создать карту.");
        return;
    }
    place_at_start(player, floor.map);

    enum Direction slide = DIR_NONE;
    int end_of_input = 0;
    for (;;) {
        struct Map *map = floor.map;
        print_adventure(&floor, player, clock);
        enum Direction direction = read_direction(slide, &end_of_input);
        if (end_of_input) {
            break;
        }
        if (direction == DIR_QUIT) {
            if (map->cells[player->y][player->x] == TILE_UP) {
                puts("Фермер вернулся домой.");
                break;
            }
            puts("Чтобы уйти домой, встаньте на лестницу U.");
            continue;
        }
        if (direction == DIR_NONE) {
            puts("Введите одну клавишу: W, A, S, D или Q.");
            continue;
        }

        int x = player->x;
        int y = player->y;
        map_target(direction, &x, &y);
        slide = DIR_NONE;
        if (!map_can_enter(map, x, y)) {
            puts("На пути препятствие.");
            continue;
        }
        struct Entity *entity = entity_at(floor.entities, floor.count, x, y);
        if (entity != NULL) {
            char event[LINE_SIZE];
            interact(player, entity, map->depth, item_names, event);
            puts(event);
        } else if (map->cells[y][x] == TILE_DOWN) {
            descend(&floor, player, clock);
        } else {
            player->x = x;
            player->y = y;
            player_spend_stamina(player, STEP_COST);
            if (map->cells[y][x] == TILE_ICE) {
                slide = direction;
            }
        }
        if (player->hp == 0 || player->stamina == 0 || time_until_night(clock) == 0) {
            rescue(player, clock);
            break;
        }
    }
    floor_destroy(&floor);
}
