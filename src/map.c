#include "map.h"
#include <stdlib.h>

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define MIN_OBSTACLE_CHANCE 15
#define MAX_OBSTACLE_CHANCE 30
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
            } else {
                // Верхний проход и правый столбец всегда ведут к лестницам.
                map->cells[y][x] = TILE_FLOOR;
            }
        }
    }

    map->cells[map->start_y][map->start_x - 1] = TILE_UP;
    map->cells[height - 2][width - 2] = TILE_DOWN;
    return 1;
}
