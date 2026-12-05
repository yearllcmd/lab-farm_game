#ifndef ADVENTURE_H
#define ADVENTURE_H

#include "player.h"

void adventure_run(struct Player *player, struct GameTime *clock,
                   char item_names[][MAX_NAME_LEN]);

#endif
