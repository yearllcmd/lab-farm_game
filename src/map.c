#include "map.h"
#include "entity.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define MIN_OBSTACLE_CHANCE 15
#define MAX_OBSTACLE_CHANCE 30
#define ICE_CHANCE 12
#define PERCENT 100
#define FIRST_FLOOR 1
#define STEP_COST 1
#define ACTION_COST 2
#define FLOOR_COST 5
#define FLOOR_REWARD 10

enum Direction {
    DIR_NONE, DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT, DIR_QUIT
};

static void map_clear(struct Map *map);

static int map_allocate(struct Map *map, int width, int height)
{
    map->cells = malloc((size_t)height * sizeof *map->cells);
    if (map->cells == NULL) {
        return 0;
    }

    map->width = width;
    map->height = 0;
    for (int y = 0; y < height; y++) {
        map->cells[y] = malloc((size_t)width * sizeof *map->cells[y]);
        if (map->cells[y] == NULL) {
            // Если выделилась только часть карты, освобождаем готовые строки.
            map_clear(map);
            return 0;
        }
        map->height++;
    }
    return 1;
}

static enum Direction parse_direction(const char line[])
{
    if (line[0] == '\0' || line[1] != '\0') {
        return DIR_NONE;
    }

    switch (tolower((unsigned char)line[0])) {
    case 'w': return DIR_UP;
    case 'a': return DIR_LEFT;
    case 's': return DIR_DOWN;
    case 'd': return DIR_RIGHT;
    case 'q': return DIR_QUIT;
    default: return DIR_NONE;
    }
}

static void map_target(enum Direction direction, int *x, int *y)
{
    switch (direction) {
    case DIR_UP:    (*y)--; break;
    case DIR_LEFT:  (*x)--; break;
    case DIR_DOWN:  (*y)++; break;
    case DIR_RIGHT: (*x)++; break;
    default: break;
    }
}

static int map_can_enter(const struct Map *map, int x, int y)
{
    if (x < 0 || y < 0 || x >= map->width || y >= map->height) {
        return 0;
    }
    char tile = map->cells[y][x];
    return tile != TILE_WALL && tile != TILE_TREE && tile != TILE_ROCK;
}

static void map_clear(struct Map *map)
{
    for (int y = 0; y < map->height; y++) {
        free(map->cells[y]);
    }
    free(map->cells);
    map->cells = NULL;
    map->height = 0;
    map->width = 0;
}

static int random_between(int min, int max)
{
    return min + rand() % (max - min + 1);
}

static int map_generate(struct Map *map, int depth)
{
    int width = random_between(MIN_MAP_SIZE, MAX_MAP_SIZE);
    int height = random_between(MIN_MAP_SIZE, MAX_MAP_SIZE);
    int chance = random_between(MIN_OBSTACLE_CHANCE, MAX_OBSTACLE_CHANCE);

    if (!map_allocate(map, width, height)) {
        return 0;
    }

    map->depth = depth;
    map->start_x = 2;
    map->start_y = 1;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            if (x == 0 || y == 0 || x == width - 1 || y == height - 1) {
                map->cells[y][x] = TILE_WALL;
            } else if (x == map->start_x - 1 && y == map->start_y) {
                map->cells[y][x] = TILE_UP;
            } else if (x == width - 2 && y == height - 2) {
                map->cells[y][x] = TILE_DOWN;
            } else if (x == map->start_x && y == map->start_y + 1) {
                // Эта льдина доступна сразу со старта на любом этаже.
                map->cells[y][x] = TILE_ICE;
            } else if (y != map->start_y && x != width - 2 && rand() % PERCENT < chance) {
                map->cells[y][x] = rand() % 2 == 0 ? TILE_TREE : TILE_ROCK;
            } else if (y != map->start_y && x != width - 2 && rand() % PERCENT < ICE_CHANCE) {
                map->cells[y][x] = TILE_ICE;
            } else {
                // Верхний проход и правый столбец всегда ведут к лестницам.
                map->cells[y][x] = TILE_FLOOR;
            }
        }
    }

    return 1;
}

static struct Map *map_create(int depth)
{
    struct Map *map = calloc(1, sizeof *map);
    if (map != NULL && !map_generate(map, depth)) {
        free(map);
        return NULL;
    }
    return map;
}

static void map_destroy(struct Map *map)
{
    if (map != NULL) {
        map_clear(map);
        printf("Память структуры по адресу %p освобождена\n", (void *)map);
        free(map);
    }
}

// Поход в подземелье

struct Floor {
    struct Map *map;
    struct Entity *entities;
    int count;
};

struct Expedition {
    struct Floor floor;
    enum Direction slide;
    int resources;
    int monsters;
    char event[LINE_SIZE];
};

enum TurnResult {
    KEEP_PLAYING, RETURN_HOME, FAINTED, INPUT_ENDED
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

static void print_adventure(const struct Expedition *trip, const struct Player *player,
                            const struct GameTime *clock)
{
    clear_screen();
    putchar('\n');
    const struct Floor *floor = &trip->floor;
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
    printf("Последнее событие: %s\n", trip->event);
}

static int descend(struct Floor *floor, struct Player *player, struct GameTime *clock)
{
    struct Floor next = {0};
    if (!floor_create(&next, floor->map->depth + 1)) {
        return 0;
    }

    floor_destroy(floor);
    *floor = next;
    place_at_start(player, floor->map);
    player_spend_stamina(player, FLOOR_COST);
    time_advance(clock, 1);
    player->gold += FLOOR_REWARD * floor->map->depth;
    return 1;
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
        return slide;
    }

    char line[LINE_SIZE];
    printf("W/A/S/D — шаг, Q — домой с лестницы U: ");
    int status = try_read_line(line, LINE_SIZE);
    *end_of_input = status < 0;
    return status > 0 ? parse_direction(line) : DIR_NONE;
}

static void interact(struct Expedition *trip, struct Player *player, struct Entity *entity,
                     char item_names[][MAX_NAME_LEN])
{
    char *event = trip->event;
    player_spend_stamina(player, ACTION_COST);
    if (player->stamina == 0) {
        snprintf(event, LINE_SIZE, "Фермеру не хватило сил на действие.");
        return;
    }
    if (entity->type == ENT_HEAL) {
        entity_collect_healing(player, entity, event);
    } else if (entity->type == ENT_MONSTER) {
        trip->monsters += entity_fight(player, entity, trip->floor.map->depth,
                                      item_names[entity->drop_item_id], event);
    } else {
        trip->resources += entity_mine(player, entity, item_names[entity->drop_item_id], event);
    }
}

static enum TurnResult update_adventure(struct Expedition *trip, struct Player *player,
                                        struct GameTime *clock, enum Direction direction,
                                        char item_names[][MAX_NAME_LEN])
{
    struct Map *map = trip->floor.map;
    if (direction == DIR_QUIT) {
        if (map->cells[player->y][player->x] == TILE_UP) {
            return RETURN_HOME;
        }
        snprintf(trip->event, sizeof trip->event, "Чтобы уйти домой, встаньте на лестницу U.");
        return KEEP_PLAYING;
    }
    if (direction == DIR_NONE) {
        snprintf(trip->event, sizeof trip->event, "Введите одну клавишу: W, A, S, D или Q.");
        return KEEP_PLAYING;
    }

    int x = player->x;
    int y = player->y;
    map_target(direction, &x, &y);
    int was_sliding = trip->slide != DIR_NONE;
    trip->slide = DIR_NONE;
    if (!map_can_enter(map, x, y)) {
        snprintf(trip->event, sizeof trip->event, "%s",
                 was_sliding ? "Скольжение остановилось у препятствия." : "На пути препятствие.");
        return KEEP_PLAYING;
    }

    struct Entity *entity = entity_at(trip->floor.entities, trip->floor.count, x, y);
    if (entity != NULL) {
        interact(trip, player, entity, item_names);
    } else if (map->cells[y][x] == TILE_DOWN) {
        int moved = descend(&trip->floor, player, clock);
        snprintf(trip->event, sizeof trip->event, "%s",
                 moved ? "Фермер спустился на новый этаж." : "Не удалось создать новый этаж.");
    } else {
        player->x = x;
        player->y = y;
        player_spend_stamina(player, STEP_COST);
        if (map->cells[y][x] == TILE_ICE) {
            trip->slide = direction;
        }
        const char *event = "Фермер сделал шаг.";
        if (trip->slide != DIR_NONE) {
            event = "Лёд! Фермер скользит дальше.";
        } else if (was_sliding) {
            event = "Фермер выехал со льда.";
        }
        snprintf(trip->event, sizeof trip->event, "%s", event);
    }

    return player->hp == 0 || player->stamina == 0 || time_until_night(clock) == 0
           ? FAINTED : KEEP_PLAYING;
}

static void write_trip(const struct Expedition *trip, const struct Player *player,
                       const struct GameTime *clock, enum TurnResult result)
{
    FILE *diary = fopen(DIARY_FILE, "a");
    if (diary == NULL) {
        printf("Не удалось открыть %s.\n", DIARY_FILE);
        return;
    }
    const char *reason = "Возвращение домой";
    if (result == FAINTED) {
        reason = "Обморок";
    } else if (result == INPUT_ENDED) {
        reason = "Ввод завершён";
    }
    int written = fprintf(diary, "Поход фермера %s. День %d, %02d:00, этаж %d. %s.\n"
                          "Ресурсов добыто: %d. Монстров побеждено: %d.\n\n",
                          player->name, clock->day, clock->hour, trip->floor.map->depth,
                          reason, trip->resources, trip->monsters);
    int closed = fclose(diary);
    if (written < 0 || closed != 0) {
        printf("Не удалось записать отчёт в %s.\n", DIARY_FILE);
    }
}

void adventure_run(struct Player *player, struct GameTime *clock,
                   char item_names[][MAX_NAME_LEN])
{
    if (player->stamina == 0 || time_until_night(clock) == 0) {
        puts("Сначала отдохните. Сейчас нельзя отправиться в поход.");
        return;
    }

    struct Expedition trip = {0};
    if (!floor_create(&trip.floor, FIRST_FLOOR)) {
        puts("Не удалось создать карту.");
        return;
    }
    place_at_start(player, trip.floor.map);
    snprintf(trip.event, sizeof trip.event, "Начало похода.");
    print_adventure(&trip, player, clock);

    enum TurnResult result = KEEP_PLAYING;
    while (result == KEEP_PLAYING) {
        // Сначала читаем команду, потом меняем состояние и рисуем результат.
        int end_of_input = 0;
        enum Direction direction = read_direction(trip.slide, &end_of_input);
        result = end_of_input ? INPUT_ENDED
                 : update_adventure(&trip, player, clock, direction, item_names);
        if (result == KEEP_PLAYING || result == FAINTED) {
            print_adventure(&trip, player, clock);
        }
    }

    write_trip(&trip, player, clock, result);
    floor_destroy(&trip.floor);
    if (result == FAINTED) {
        rescue(player, clock);
    } else if (result == RETURN_HOME) {
        puts("Фермер вернулся домой.");
    }
}
