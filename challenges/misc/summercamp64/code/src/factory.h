#ifndef __SC_FACTORY_H
#define __SC_FACTORY_H

#include "world.h"
#include "nanobot.h"
#include "helper.h"

extern sprite_t *sprites[5];
typedef struct factory_state_s
{
    world_object_t *object;
    factory_properties_t *props;
    int initial_health;
    int remaining_health;
    int ticks_since_last_spawn;
    int ticks_since_last_wave;
    bool spawning_wave;
    int ticks_before_next_spawn;
    int ticks_before_next_wave;
    int nanobots_spawned_in_current_wave;
    int nanobots_before_end_of_wave;
    int invulnerability_ticks;
    struct factory_state_s *next_factory;
} factory_state_t;

extern factory_state_t *factory_state;

void free_factory(void);
result_t load_factory_sprites(void);
result_t register_factories(world_t *world);
result_t update_factories(world_t *world);
result_t update_factory(world_t *world, factory_state_t *factory);
void factory_draw(factory_state_t *factory_state);
void factories_draw();

#endif // __SC_FACTORY_H
