#include "../map.h"
#include <assert.h>
#include <stdlib.h>

int main(void)
{
    srand(4);
    for (int depth = 1; depth <= 50; depth++) {
        struct Map map = {0};
        assert(map_generate(&map, depth));
        assert(map.width >= 5 && map.width <= 30);
        assert(map.height >= 5 && map.height <= 30);
        assert(map.depth == depth);
        assert(map.cells[map.start_y][map.start_x - 1] == TILE_UP);
        assert(map.cells[map.start_y + 1][map.start_x] == TILE_ICE);
        assert(map.cells[map.height - 2][map.width - 2] == TILE_DOWN);
        assert(!map_can_enter(&map, -1, 0));
        assert(!map_can_enter(&map, map.width, map.start_y));
        for (int x = map.start_x; x < map.width - 1; x++) {
            assert(map_can_enter(&map, x, map.start_y));
        }
        for (int y = 0; y < map.height; y++) {
            assert(!map_can_enter(&map, 0, y));
            assert(!map_can_enter(&map, map.width - 1, y));
        }
        map_clear(&map);
        assert(map.cells == NULL);
    }

    int x = 2, y = 2;
    map_target(parse_direction("S"), &x, &y);
    assert(x == 2 && y == 3);
    assert(parse_direction("ss") == DIR_NONE);
    assert(parse_direction("") == DIR_NONE);
    return 0;
}
