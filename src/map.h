#ifndef MAP_H
#define MAP_H

enum Tile {
    TILE_WALL = '#',
    TILE_FLOOR = '.',
    TILE_TREE = 'T',
    TILE_ROCK = 'R',
    TILE_ICE = '~',
    TILE_UP = 'U',
    TILE_DOWN = 'D'
};

enum Direction {
    DIR_NONE, DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT, DIR_QUIT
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
struct Map *map_create(int depth);
void map_destroy(struct Map *map);
enum Direction parse_direction(const char line[]);
void map_target(enum Direction direction, int *x, int *y);
int map_can_enter(const struct Map *map, int x, int y);
void map_print(const struct Map *map, int player_x, int player_y);

#endif
