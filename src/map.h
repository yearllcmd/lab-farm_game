#ifndef MAP_H
#define MAP_H

enum Tile {
    TILE_WALL = '#',
    TILE_FLOOR = '.',
    TILE_TREE = 'T',
    TILE_ROCK = 'R',
    TILE_UP = 'U',
    TILE_DOWN = 'D'
};

struct Map {
    char **cells;
    int width;
    int height;
    int depth;
    int start_x, start_y;
};

int map_allocate(struct Map *map, int width, int height);
void map_clear(struct Map *map);
int map_generate(struct Map *map, int depth);

#endif
