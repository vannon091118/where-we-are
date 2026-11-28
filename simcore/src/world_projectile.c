/* Pfeile und Geschosse.

   Ein Abschuss ist ein echter Zustandsübergang: `world_fire_projectile` legt ein
   Geschoss mit Position, Richtung und Steiggeschwindigkeit in die Welt, der Tick
   bewegt es, und es verschwindet wieder — als Treffer, als Aufschlag auf dem
   Boden oder als Fehlschlag am Ziel.

   Gerechnet wird ausschließlich mit ganzen Zahlen in Festkomma-Kacheln
   (simcore_fixed_t, 1e6 je Kachel). Waagerecht fliegt das Geschoss gleichmäßig,
   senkrecht wirkt die Schwerkraft. Die Steiggeschwindigkeit löst die Ballistik
   auf die Zielhöhe; mehr als PROJECTILE_LIFT_MAX kann der Bogen nicht heben,
   dann fliegt der Pfeil zu flach und kommt vor dem Ziel herunter. Daraus folgt
   die Reichweite von selbst, ohne eine zweite Regel. */
#include "world_internal.h"

#include <string.h>

/* Ganzzahlige Wurzel (Newton). Kein Gleitkomma, kein Bibliotheksaufruf. */
static uint64_t isqrt_u64(uint64_t value) {
    if (value == 0) {
        return 0;
    }
    uint64_t root = value;
    uint64_t next = (root + 1) / 2;
    while (next < root) {
        root = next;
        next = (root + value / root) / 2;
    }
    return root;
}

int world_has_projectile_history(const simcore_world_t *world) {
    return world->shots_fired > 0 || world->projectile_count > 0;
}

size_t projectile_block_size(uint32_t projectile_count) {
    return (size_t)PROJECTILE_BLOCK_HEAD + (size_t)projectile_count * (size_t)PROJECTILE_RECORD_SIZE;
}

simcore_result_t world_fire_projectile(simcore_world_t *world, uint32_t from_site,
                                       uint32_t target_site, int64_t speed) {
    if (!world) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_site_t *from = find_site_const(world, from_site);
    const simcore_site_t *target = find_site_const(world, target_site);
    if (!from || !target) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    /* Auf sich selbst zu schießen ergibt keine Bahn. */
    if (from_site == target_site) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (world->projectile_count >= SIMCORE_MAX_PROJECTILES) {
        return SIMCORE_ERR_PROJECTILE_LIMIT;
    }

    simcore_fixed_t dx = simcore_fixed_from_int((int64_t)target->x - (int64_t)from->x);
    simcore_fixed_t dy = simcore_fixed_from_int((int64_t)target->y - (int64_t)from->y);
    uint64_t adx = dx < 0 ? (uint64_t)(-dx) : (uint64_t)dx;
    uint64_t ady = dy < 0 ? (uint64_t)(-dy) : (uint64_t)dy;
    uint64_t distance = isqrt_u64(adx * adx + ady * ady);
    if (distance == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    int64_t rate = speed > 0 ? speed : PROJECTILE_SPEED;
    if (rate > PROJECTILE_SPEED_MAX) {
        rate = PROJECTILE_SPEED_MAX;
    }

    /* Flugdauer auf ganze Ticks aufrunden: das Geschoss kommt im Tick an, in
       dem der waagerechte Weg zurückgelegt ist. */
    uint64_t flight = (distance + (uint64_t)rate - 1u) / (uint64_t)rate;
    if (flight < 1) {
        flight = 1;
    }
    if (flight > (uint64_t)PROJECTILE_MAX_TICKS) {
        flight = (uint64_t)PROJECTILE_MAX_TICKS;
    }

    /* Ballistik im Takt des Ticks: der Tick addiert erst die Steiggeschwindigkeit
       und zieht dann die Schwerkraft ab. Höhe nach n Ticks ist damit
       h0 + n*v - g*n*(n-1)/2; nach v aufgelöst ergibt das den Schusswinkel. */
    int64_t ticks = (int64_t)flight;
    int64_t lift = PROJECTILE_AIM_HEIGHT - PROJECTILE_LAUNCH_HEIGHT;
    int64_t drop = (PROJECTILE_GRAVITY * ticks * (ticks - 1)) / 2;
    int64_t vertical = (lift + drop) / ticks;
    if (vertical > PROJECTILE_LIFT_MAX) {
        vertical = PROJECTILE_LIFT_MAX;
    }
    if (vertical < -PROJECTILE_LIFT_MAX) {
        vertical = -PROJECTILE_LIFT_MAX;
    }

    simcore_projectile_t *shot = &world->projectiles[world->projectile_count];
    memset(shot, 0, sizeof(*shot));
    world->projectile_serial += 1;
    shot->id = world->projectile_serial;
    shot->target = target_site;
    /* Richtung je Tick, ganzzahlig geteilt: dieselbe Eingabe, dieselbe Bahn. */
    shot->dir_x = (int32_t)(dx * rate / (int64_t)distance);
    shot->dir_y = (int32_t)(dy * rate / (int64_t)distance);
    shot->x = (int32_t)simcore_fixed_from_int(from->x);
    shot->y = (int32_t)simcore_fixed_from_int(from->y);
    shot->height = (int32_t)PROJECTILE_LAUNCH_HEIGHT;
    shot->vertical = (int32_t)vertical;
    shot->ticks_left = (int32_t)flight;
    shot->ticks = 0;
    world->projectile_count += 1;
    world->shots_fired += 1;
    return SIMCORE_OK;
}

void world_step_projectiles(simcore_world_t *world) {
    if (world->projectile_count == 0) {
        return;
    }
    uint32_t kept = 0;
    for (uint32_t i = 0; i < world->projectile_count; ++i) {
        simcore_projectile_t shot = world->projectiles[i];
        shot.ticks += 1;
        shot.x += shot.dir_x;
        shot.y += shot.dir_y;
        shot.height += shot.vertical;
        shot.vertical -= (int32_t)PROJECTILE_GRAVITY;
        if (shot.ticks_left > 0) {
            shot.ticks_left -= 1;
        }

        /* Erst der Boden, dann das Ziel: was unten liegt, trifft nicht mehr. */
        int result = 0;
        if (shot.height <= 0) {
            result = PROJECTILE_RESULT_GROUND;
        } else if (shot.ticks_left == 0) {
            int64_t gap = (int64_t)shot.height - PROJECTILE_AIM_HEIGHT;
            if (gap < 0) {
                gap = -gap;
            }
            result = gap <= PROJECTILE_HIT_RADIUS ? PROJECTILE_RESULT_HIT
                                                 : PROJECTILE_RESULT_WHIFF;
        }

        if (result == 0) {
            world->projectiles[kept] = shot;
            kept += 1;
            continue;
        }
        world->last_shot_target = shot.target;
        world->last_shot_result = result;
        world->last_shot_ticks = shot.ticks;
        if (result == PROJECTILE_RESULT_HIT) {
            world->shots_hit += 1;
        } else if (result == PROJECTILE_RESULT_GROUND) {
            world->shots_landed += 1;
        } else {
            world->shots_missed += 1;
        }
    }
    for (uint32_t i = kept; i < world->projectile_count; ++i) {
        memset(&world->projectiles[i], 0, sizeof(world->projectiles[i]));
    }
    world->projectile_count = kept;
}

/* ---------- Anzeige und Prüfung ---------- */

simcore_result_t simcore_get_projectile_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = world->projectile_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_projectile(const simcore_world_t *world, uint32_t index,
                                        simcore_projectile_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= world->projectile_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_projectile_t *shot = &world->projectiles[index];
    out_view->id = shot->id;
    out_view->target = shot->target;
    out_view->x = shot->x;
    out_view->y = shot->y;
    out_view->height = shot->height;
    out_view->ticks = shot->ticks;
    out_view->flight = shot->ticks + shot->ticks_left;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_shot_stats(const simcore_world_t *world, simcore_shot_stats_t *out_stats) {
    if (!out_stats) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    out_stats->fired = world->shots_fired;
    out_stats->hit = world->shots_hit;
    out_stats->landed = world->shots_landed;
    out_stats->missed = world->shots_missed;
    out_stats->last_target = world->last_shot_target;
    out_stats->last_result = world->last_shot_result;
    out_stats->last_ticks = world->last_shot_ticks;
    return SIMCORE_OK;
}

/* ---------- Save ---------- */

void serialize_projectiles(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;
    write_u32_le(out + pos, world->projectile_count);
    pos += 4;
    write_u32_le(out + pos, world->shots_fired);
    pos += 4;
    write_u32_le(out + pos, world->shots_hit);
    pos += 4;
    write_u32_le(out + pos, world->shots_landed);
    pos += 4;
    write_u32_le(out + pos, world->shots_missed);
    pos += 4;
    write_u32_le(out + pos, world->last_shot_target);
    pos += 4;
    write_u32_le(out + pos, (uint32_t)world->last_shot_result);
    pos += 4;
    write_u32_le(out + pos, (uint32_t)world->last_shot_ticks);
    pos += 4;
    write_u32_le(out + pos, world->projectile_serial);
    pos += 4;

    for (uint32_t i = 0; i < world->projectile_count; ++i) {
        const simcore_projectile_t *shot = &world->projectiles[i];
        write_u32_le(out + pos, shot->id);
        pos += 4;
        write_u32_le(out + pos, shot->target);
        pos += 4;
        write_i32_le(out + pos, shot->x);
        pos += 4;
        write_i32_le(out + pos, shot->y);
        pos += 4;
        write_i32_le(out + pos, shot->height);
        pos += 4;
        write_i32_le(out + pos, shot->vertical);
        pos += 4;
        write_i32_le(out + pos, shot->dir_x);
        pos += 4;
        write_i32_le(out + pos, shot->dir_y);
        pos += 4;
        write_i32_le(out + pos, shot->ticks_left);
        pos += 4;
        write_i32_le(out + pos, shot->ticks);
        pos += 4;
    }
}

simcore_result_t load_projectiles(simcore_world_t *world, const uint8_t *in, size_t size) {
    if (size < (size_t)PROJECTILE_BLOCK_HEAD) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    uint32_t count = read_u32_le(in);
    if (count > SIMCORE_MAX_PROJECTILES
        || size != projectile_block_size(count)) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    uint32_t fired = read_u32_le(in + 4);
    uint32_t hit = read_u32_le(in + 8);
    uint32_t landed = read_u32_le(in + 12);
    uint32_t missed = read_u32_le(in + 16);
    int32_t last_result = (int32_t)read_u32_le(in + 24);
    if (fired == 0 && count == 0) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    if (hit + landed + missed > fired) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    if (last_result < SIMCORE_SHOT_NONE || last_result > SIMCORE_SHOT_MISS) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    world->projectile_count = count;
    world->shots_fired = fired;
    world->shots_hit = hit;
    world->shots_landed = landed;
    world->shots_missed = missed;
    world->last_shot_target = read_u32_le(in + 20);
    world->last_shot_result = last_result;
    world->last_shot_ticks = (int32_t)read_u32_le(in + 28);
    world->projectile_serial = read_u32_le(in + 32);
    if (world->projectile_serial < fired) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    size_t pos = (size_t)PROJECTILE_BLOCK_HEAD;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_projectile_t *shot = &world->projectiles[i];
        shot->id = read_u32_le(in + pos);
        pos += 4;
        shot->target = read_u32_le(in + pos);
        pos += 4;
        shot->x = read_i32_le(in + pos);
        pos += 4;
        shot->y = read_i32_le(in + pos);
        pos += 4;
        shot->height = read_i32_le(in + pos);
        pos += 4;
        shot->vertical = read_i32_le(in + pos);
        pos += 4;
        shot->dir_x = read_i32_le(in + pos);
        pos += 4;
        shot->dir_y = read_i32_le(in + pos);
        pos += 4;
        shot->ticks_left = read_i32_le(in + pos);
        pos += 4;
        shot->ticks = read_i32_le(in + pos);
        pos += 4;
        if (shot->id == 0 || shot->ticks < 0 || shot->ticks_left < 0) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        if (shot->id > world->projectile_serial) {
            world->projectile_serial = shot->id;
        }
    }
    return SIMCORE_OK;
}
