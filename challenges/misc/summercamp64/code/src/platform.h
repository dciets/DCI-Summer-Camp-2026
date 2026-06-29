#ifndef __SC_PLATFORM_H
#define __SC_PLATFORM_H
#include "world.h"
#include "helper.h"
#include <libdragon.h>

typedef struct platform_s
{
    int platform_id;
    int current_move_offset;
    platform_properties_t *properties;
    world_object_t **objects;
} platform_t;

extern platform_t **platforms;
extern int num_platforms;

result_t register_platforms(world_t *world);
result_t register_platform(world_object_t *obj);
void update_platforms(world_t *world);
platform_properties_t *get_platform_properties(world_object_t *obj);
platform_t *get_platform_by_id(int platform_id);
void free_platforms(void);

#endif // __SC_PLATFORM_H
