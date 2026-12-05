#include "map.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define MIN_OBSTACLE_CHANCE 15
#define MAX_OBSTACLE_CHANCE 30
#define ICE_CHANCE 12
#define PERCENT 100

int map_allocate(struct Map *map, int width, int height)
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

enum Direction parse_direction(const char line[])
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

void map_target(enum Direction direction, int *x, int *y)
{
    switch (direction) {
    case DIR_UP:    (*y)--; break;
    case DIR_LEFT:  (*x)--; break;
    case DIR_DOWN:  (*y)++; break;
    case DIR_RIGHT: (*x)++; break;
    default: break;
    }
}

int map_can_enter(const struct Map *map, int x, int y)
{
    if (x < 0 || y < 0 || x >= map->width || y >= map->height) {
        return 0;
    }
    char tile = map->cells[y][x];
    return tile != TILE_WALL && tile != TILE_TREE && tile != TILE_ROCK;
}

void map_print(const struct Map *map, int player_x, int player_y)
{
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            putchar(x == player_x && y == player_y ? '@' : map->cells[y][x]);
        }
        putchar('\n');
    }
}

void map_clear(struct Map *map)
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

int map_generate(struct Map *map, int depth)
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

    map->cells[map->start_y][map->start_x - 1] = TILE_UP;
    // Оставляем хотя бы одну льдину, до которой можно дойти со старта.
    map->cells[map->start_y + 1][map->start_x] = TILE_ICE;
    map->cells[height - 2][width - 2] = TILE_DOWN;
    return 1;
}

struct Map *map_create(int depth)
{
    struct Map *map = calloc(1, sizeof *map);
    if (map != NULL && !map_generate(map, depth)) {
        free(map);
        return NULL;
    }
    return map;
}

void map_destroy(struct Map *map)
{
    if (map != NULL) {
        map_clear(map);
        printf("Память структуры по адресу %p освобождена\n", (void *)map);
        free(map);
    }
}
