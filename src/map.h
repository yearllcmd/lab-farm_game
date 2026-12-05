#ifndef MAP_H
#define MAP_H

#include "utils.h"

struct Player;

enum Tile {
    TILE_WALL = '#',
    TILE_FLOOR = '.',
    TILE_TREE = 'T',
    TILE_ROCK = 'R',
    TILE_ICE = '~',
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

void adventure_run(struct Player *player, struct GameTime *clock,
                   char item_names[][MAX_NAME_LEN]);

#endif
