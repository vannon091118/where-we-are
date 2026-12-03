#ifndef SIMCORE_FIELD_H_INCLUDED
#define SIMCORE_FIELD_H_INCLUDED
#ifdef __cplusplus
extern "C" {
#endif
#include "simcore_types.h"

/* D-81: Die Region ist eine Roehre. x laeuft am Rand auf die andere Seite,
   y endet an den Polen und wird geklemmt. Der Sampler ist die einzige Naht:
   Kamera und Anzeige fragen ihn, sie rechnen die Karte nicht nach. Der
   Generator traegt SIMCORE_FIELD_VERSION 2; das Save prueft dieselbe Zahl
   und weist Karten aus der Zeit vor dem Wrap ab. */

/* V-47: Zwei Seed-Vertraege. Referenzlaeufe (Paritaet, Golden, Belege) nutzen
   genau diesen Wert; ein Spiel-Lauf zieht einen eigenen ueber
   simcore_seed_player und nie den Referenzwert. */
#define SIMCORE_REFERENCE_SEED UINT64_C(20261128)

typedef enum {
    SIMCORE_MATERIAL_NONE = 0,
    SIMCORE_MATERIAL_WATER = 1,
    SIMCORE_MATERIAL_SAND = 2,
    SIMCORE_MATERIAL_SOIL = 3,
    SIMCORE_MATERIAL_STONE = 4,
    SIMCORE_MATERIAL_WOOD = 5,
    SIMCORE_MATERIAL_COUNT = 6
} simcore_material_t;

typedef enum {
    SIMCORE_BIOME_POLAR = 0,
    SIMCORE_BIOME_BOREAL = 1,
    SIMCORE_BIOME_TEMPERATE = 2,
    SIMCORE_BIOME_TROPICAL = 3,
    SIMCORE_BIOME_COUNT = 4
} simcore_biome_t;

/* Ein Sample nennt das Feld, auf das der Zugriff faellt, und die daraus
   abgeleiteten Groessen. `wrapped_x` und `clamped_y` sagen, ob der Aufruf
   ausserhalb lag; der Wert selbst ist dann der der Gegenseite beziehungsweise
   des Polrands. */
typedef struct {
    int32_t col;
    int32_t row;
    uint8_t terrain;
    uint8_t height;
    uint8_t material;
    uint8_t biome;
    uint8_t wrapped_x;
    uint8_t clamped_y;
} simcore_field_sample_t;

/* Feldindex auf die Karte legen: x umlaufend, y geklemmt. */
int32_t simcore_field_col(int32_t col);
int32_t simcore_field_row(int32_t row);

/* Abgeleitete Groessen ohne Welt: Hoehenband 0..3, Material und Biom. Das Biom
   folgt dem Breitengrad; T3 legt Eis und Schnee auf dieselben Baender. */
uint8_t simcore_field_height_of(uint8_t terrain);
uint8_t simcore_field_material_of(uint8_t terrain);
uint8_t simcore_field_biome_of(int32_t row);

/* Sampling ueber die Naht. Werte ausserhalb von x werden umlaufend gelesen,
   ausserhalb von y auf den Pol geklemmt; alle abgeleiteten Werte folgen. */
simcore_result_t simcore_sample_field(const simcore_world_t *world, int32_t col,
                                      int32_t row,
                                      simcore_field_sample_t *out_sample);

uint64_t simcore_seed_reference(void);
uint64_t simcore_seed_player(uint64_t entropy);

#ifdef __cplusplus
}
#endif
#endif /* SIMCORE_FIELD_H_INCLUDED */
