#include "../player.h"
#include <assert.h>
#include <stddef.h>

int main(void)
{
    struct Player *player = player_create("Test");
    assert(player != NULL);
    const struct Equipment hat = {"Hat", EQUIP_HEAD, 10, 0};
    const struct Equipment boots = {"Boots", EQUIP_FEET, 0, 15};
    player_set_equipment(player, &hat);
    player_set_equipment(player, &boots);
    player_set_equipment(player, &hat);
    assert(player->hp == 100 && player->max_hp == 110);
    assert(player->stamina == 50 && player->max_stamina == 65);
    player_restore(player);
    assert(player->hp == 110 && player->stamina == 65);
    const struct Equipment empty = {.slot = EQUIP_HEAD};
    player_set_equipment(player, &empty);
    assert(player->hp == 100 && player->max_hp == 100);
    assert(player->stamina == 65 && player->max_stamina == 65);
    player_spend_stamina(player, 100);
    assert(player->stamina == 0);
    player_destroy(player);

    struct GameTime clock = {1, 23};
    assert(time_until_night(&clock) == 3);
    time_advance(&clock, 3);
    assert(clock.day == 2 && clock.hour == 2);
    assert(time_until_night(&clock) == 0);
    time_next_morning(&clock);
    assert(clock.day == 2 && clock.hour == 8);
    time_sleep(&clock);
    assert(clock.day == 3 && clock.hour == 8);
    return 0;
}
