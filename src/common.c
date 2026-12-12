#include "common.h"

#include <string.h>

static const char *const s_dir_names[DIR_COUNT] = { "down", "up", "left", "right" };

Direction dir_from_name(const char *name)
{
    for (int i = 0; i < DIR_COUNT; i++) {
        if (strcmp(name, s_dir_names[i]) == 0) {
            return (Direction)i;
        }
    }
    return DIR_DOWN;
}

const char *dir_name(Direction d)
{
    return ((int)d >= 0 && d < DIR_COUNT) ? s_dir_names[d] : "down";
}
