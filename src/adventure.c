#include "adventure.h"
#include "map.h"
#include <stdio.h>

#define FIRST_FLOOR 1
#define STEP_COST 1
#define FLOOR_COST 5
#define FLOOR_REWARD 10

static void place_at_start(struct Player *player, const struct Map *map)
{
    player->x = map->start_x;
    player->y = map->start_y;
}

static void print_adventure(const struct Map *map, const struct Player *player,
                            const struct GameTime *clock)
{
    putchar('\n');
    map_print(map, player->x, player->y);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | День %d, %02d:00\n",
           player->hp, player->max_hp, player->stamina, player->max_stamina,
           player->gold, map->depth, clock->day, clock->hour);
}

static void descend(struct Map **map, struct Player *player, struct GameTime *clock)
{
    struct Map *next = map_create((*map)->depth + 1);
    if (next == NULL) {
        puts("Не удалось создать новый этаж.");
        return;
    }

    map_destroy(*map);
    *map = next;
    place_at_start(player, next);
    player_spend_stamina(player, FLOOR_COST);
    time_advance(clock, 1);
    player->gold += FLOOR_REWARD * next->depth;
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

void adventure_run(struct Player *player, struct GameTime *clock)
{
    if (player->stamina == 0 || time_until_night(clock) == 0) {
        puts("Сначала отдохните. Сейчас нельзя отправиться в поход.");
        return;
    }

    struct Map *map = map_create(FIRST_FLOOR);
    if (map == NULL) {
        puts("Не удалось создать карту.");
        return;
    }
    place_at_start(player, map);

    enum Direction slide = DIR_NONE;
    int end_of_input = 0;
    for (;;) {
        print_adventure(map, player, clock);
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
        if (map->cells[y][x] == TILE_DOWN) {
            descend(&map, player, clock);
        } else {
            player->x = x;
            player->y = y;
            player_spend_stamina(player, STEP_COST);
            if (map->cells[y][x] == TILE_ICE) {
                slide = direction;
            }
        }
        if (player->stamina == 0 || time_until_night(clock) == 0) {
            rescue(player, clock);
            break;
        }
    }
    map_destroy(map);
}
