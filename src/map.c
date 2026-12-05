#include "map.h"
#include <stdlib.h>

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
