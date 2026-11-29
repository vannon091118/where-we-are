#ifndef WORLD_WATER_H
#define WORLD_WATER_H

#include "simcore.h"
#include <stddef.h>
#include <stdint.h>

struct simcore_world;

/* Wasser-Simulation (M3): deterministische Wasser-Level pro Zelle mit
   Doppelpuffer-Update, Quellen, Senken, Verdunstung und Permeabilität. */

#define WATER_LEVEL_MAX 1000000     /* volles Becken in Milli-Einheiten */
#define WATER_LEVEL_MIN 0           /* trocken */
#define WATER_EVAPORATION 1000      /* Verdunstung pro Tag in Milli-Einheiten */
#define WATER_PERMEABILITY_BASE 5000 /* Basissickerung pro Tick in Milli-Einheiten */
#define WATER_SOURCE_INFLOW 20000   /* Zufluss je Quelle pro Tick */

/* Zell-Typen für die Wasser-Simulation. */
#define WATER_CELL_DRY 0
#define WATER_CELL_SOURCE 1
#define WATER_CELL_SINK 2
#define WATER_CELL_IMPERMEABLE 3

/* Ein Zell-Wasser-Level mit Typ. */
typedef struct {
    int32_t level_milli;   /* aktueller Wasser-Level in Milli-Einheiten */
    uint8_t cell_type;     /* WATER_CELL_* */
} simcore_water_cell_t;

/* Wasser-Zustand der Welt: Double-Buffer für deterministischen Update. */
typedef struct {
    simcore_water_cell_t current[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    simcore_water_cell_t next[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    uint32_t tick_version; /* Initialisierungs-Marke */
} simcore_water_t;

/* Wasser-Simulation initialisieren: alle Zellen trocken, Quellen aus der
   Gelände-Karte ableiten. */
void world_water_init(simcore_world_t *world);

/* Einen Tick Wasser simulieren (deterministisch, Doppelpuffer). */
void world_water_tick(simcore_world_t *world);

/* Wasser-Level einer Zelle abfragen. */
int32_t world_water_level(const simcore_world_t *world, int32_t col, int32_t row);

/* Wasser einer Zelle hinzufügen (Quelle/Senke). */
simcore_result_t world_water_add(simcore_world_t *world, int32_t col, int32_t row,
                                 int32_t amount_milli);

/* Save/Load für Wasser-Zustand (neue Save-Version). */
size_t world_water_save_size(void);
size_t world_water_serialize(const simcore_world_t *world, uint8_t *out);
simcore_result_t world_water_deserialize(simcore_world_t *world, const uint8_t *in,
                                         size_t size);

#endif /* WORLD_WATER_H */
