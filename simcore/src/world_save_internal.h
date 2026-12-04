/* Save-Format: Versionen, Blockgrößen und feste Satzgrößen. Reine Konstanten,
   damit world_internal.h unter der Hotzone bleibt; die Werte sind unverändert. */
#ifndef WORLD_SAVE_INTERNAL_H
#define WORLD_SAVE_INTERNAL_H

#include <stddef.h>
#include <stdint.h>

#include "simcore.h"

#define SAVE_MAGIC UINT32_C(0x524f4353)
/* Version 11 kennt den Wehrblock: optional hinter der Bevölkerungsbilanz,
   damit Welten ohne Wache im Aufbau gleich bleiben. */
#define SAVE_VERSION UINT32_C(16)
/* Version 16 traegt die Trockenheit je Region im Regionenblock (RGN4); sonst
   ist sie gleich der Vorgaengerfassung. */
#define SAVE_VERSION_WITHOUT_ARIDITY UINT32_C(15)
#define SAVE_IS_CURRENT(v) ((v) == SAVE_VERSION || (v) == SAVE_VERSION_WITHOUT_ARIDITY)
/* Version 15 kennt die Wasser-Simulation (M3): Wasser-Level pro Zelle im Save
   und im Hash. */
#define SAVE_VERSION_WITHOUT_WATER UINT32_C(14)
/* Version 13 kennt noch nicht einmal die physische Arbeitskraft der Bürger. */
#define SAVE_VERSION_WITHOUT_PHYSICS UINT32_C(13)
/* Version 12 kennt die Wachen und den Anschluss, aber noch keine Feldkarte;
   sie wird beim Laden aus dem Seed erzeugt. */
#define SAVE_VERSION_WITHOUT_FIELD UINT32_C(12)
/* Version 11 kennt die Wachen, aber noch keinen Anschluss; beide werden gelesen. */
#define SAVE_VERSION_WITHOUT_PEACE UINT32_C(11)
#define SAVE_VERSION_WITHOUT_WATCH UINT32_C(10)
/* Version 6 kennt keinen Arbeitsplatz, Version 7 kein Rezept; beide werden gelesen. */
#define SAVE_VERSION_WITHOUT_WORK UINT32_C(6)
#define SAVE_VERSION_WITHOUT_RECIPE UINT32_C(7)
/* Version 9 kennt Wissen, aber noch kein Können. */
#define SAVE_VERSION_WITHOUT_SKILL UINT32_C(9)
/* Grundblock plus Weltkarte: Heimat, Ansprüche, Räume, Besitzer je Region. */
#define SAVE_BASE_SIZE (92u + 12u)
/* Zusätzliche Rezept-Eingaben; nur zur Laufzeit angemeldet, nicht im Save. */
#define RECIPE_EXTRA_INPUTS 3u
#define SAVE_WORLD_BLOCK (SIMCORE_MAX_REGIONS * 4u)
/* Wissensblock ab v9: zehn Pools, acht Erkenntnisfelder, zwei Zähler. */
#define SAVE_KNOWLEDGE_SIZE_V9 96u
#define SAVE_KNOWLEDGE_SIZE 126u
/* Feldkarte ab Version 13: Kennung, Version, Maße, Anker und 10.240 Zellen. */
#define FIELD_BLOCK_TAG UINT32_C(0x54444c46)
#define FIELD_BLOCK_HEAD 24u
#define FIELD_BLOCK_SIZE (FIELD_BLOCK_HEAD + SIMCORE_REGION_FIELD_COLS * SIMCORE_REGION_FIELD_ROWS)
#define SAVE_FIELD_SIZE ((size_t)FIELD_BLOCK_SIZE)
/* Wasser-Save-Block (M3): 4 Byte Version + 5 Byte je Zelle (int32 Level + uint8 Typ). */
#define SAVE_WATER_SIZE (4u + (size_t)SIMCORE_REGION_FIELD_ROWS * (size_t)SIMCORE_REGION_FIELD_COLS * 5u)
#define SITE_RECORD_SIZE (16u + (24u * SIMCORE_RES_COUNT))
/* Personenrekord: 36 Byte bis Version 6, mit Arbeitsplatz 40 Byte ab Version 7,
   mit Rezept 44 Byte ab Version 8, mit physischer Arbeitskraft 56 Byte ab
   Version 14. */
#define CITIZEN_RECORD_SIZE_LEGACY 36u
#define CITIZEN_RECORD_SIZE_WITHOUT_RECIPE 40u
#define CITIZEN_RECORD_SIZE_WITHOUT_PHYSICS 44u
#define CITIZEN_RECORD_SIZE 56u
#define ROOM_RECORD_SIZE 24u

/* Bevölkerungsbilanz im Save: Tote und Ankünfte; optional, damit Welten ohne
   diese Ereignisse Byte für Byte und im Hash gleich bleiben. */
#define POPULATION_BLOCK_SIZE 8u
/* Wehrblock: Kennung, Zahl der Wachen, ein freies Wort (muss null sein). */
#define RAID_BLOCK_SIZE 20u
/* Version 11 schrieb nur die Wachen (12 Byte). */
#define RAID_BLOCK_SIZE_V11 12u
#define RAID_BLOCK_TAG UINT32_C(0x44494152)

/* Überfall: Regelzahlen in simcore_types.h, hier nur der Save-Block. */
#define PROJECTILE_BLOCK_HEAD 36u
#define PROJECTILE_RECORD_SIZE 40u
/* Wegeverschleiß (M6.3): Kennung plus ein Byte je Feld, optional. */
#define WEAR_BLOCK_TAG UINT32_C(0x52414557)
#define WEAR_BLOCK_SIZE (4u + SIMCORE_REGION_FIELD_COLS * SIMCORE_REGION_FIELD_ROWS)
/* Transport (M6.4): Kennung, Anzahl und je Träger Ressource und Menge. */
#define CARGO_BLOCK_TAG UINT32_C(0x4f474152)
#define CARGO_BLOCK_HEAD 8u
#define CARGO_RECORD_SIZE 16u

/* Regionenblock: Kennung, Zahl der Regionen, 48 Byte je Region (Gelaende,
   Besitz, Bevoelkerung, Siedlungen), Zahl der Geschichtseintraege und 16 Byte
   je Eintrag. Er steht zuletzt, hat eine feste Groesse und wird von hinten
   erkannt; ein Save ohne ihn laedt die Welt wie bisher aus dem Seed. */
#define REGION_BLOCK_TAG UINT32_C(0x4e474552)
#define REGION_BLOCK_TAG_V2 UINT32_C(0x324e4752)
#define REGION_BLOCK_TAG_V4 UINT32_C(0x344e4752)
#define REGION_BLOCK_TAG_V3 UINT32_C(0x334e4752)
#define REGION_BLOCK_VERSION_V4 4u
#define REGION_BLOCK_VERSION 3u
#define REGION_RECORD_SIZE_V4 52u
#define REGION_BLOCK_VERSION_V2 2u
#define REGION_RECORD_SIZE 48u
#define HISTORY_RECORD_SIZE 16u
/* Die alten Bloecke schrieben zwoelf Geschichtszeilen. Die Zahl bleibt hier
   eingefroren, damit ein Save von vor RGN3 weiter geladen werden kann; sie
   folgt nicht mehr SIMCORE_HISTORY_SLOTS. */
#define HISTORY_SLOTS_V1 12u
#define SAVE_REGION_SIZE_V1 ((size_t)(8u \
    + SIMCORE_MAX_REGIONS * REGION_RECORD_SIZE \
    + 4u + HISTORY_SLOTS_V1 * HISTORY_RECORD_SIZE))
#define SAVE_REGION_SIZE_V2 ((size_t)(16u \
    + SIMCORE_MAX_REGIONS * REGION_RECORD_SIZE \
    + 4u + HISTORY_SLOTS_V1 * HISTORY_RECORD_SIZE))
#define SAVE_REGION_SIZE ((size_t)(16u \
    + SIMCORE_MAX_REGIONS * REGION_RECORD_SIZE \
    + 4u + SIMCORE_HISTORY_SLOTS * HISTORY_RECORD_SIZE))
/* RGN4: 52 Byte je Region (48 + Trockenheit), sonst wie RGN3. */
#define SAVE_REGION_SIZE_V4 ((size_t)(16u \
    + SIMCORE_MAX_REGIONS * REGION_RECORD_SIZE_V4 \
    + 4u + SIMCORE_HISTORY_SLOTS * HISTORY_RECORD_SIZE))

size_t world_region_block_size(void);
size_t world_serialize_regions(const simcore_world_t *world, uint8_t *out);

#endif /* WORLD_SAVE_INTERNAL_H */
