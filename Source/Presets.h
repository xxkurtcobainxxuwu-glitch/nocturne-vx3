#pragma once
#include <vector>

// Factory programs. type: 0 HALL 1 ROOM 2 VOCAL 3 PLATE 4 EARLY 5 GATE 6 REVERSE ; mode: 0 VINTAGE 1 CLEAN 2 TAPE
// eq = 60 / 150 / 400 / 1k / 2.5k / 6k / 12k in dB. Pre-delay is a fraction of the mode's range (VINTAGE / TAPE 50 ms, CLEAN 500 ms).
// The name says the flavour, desc (shown on the display and in the menu) says what it does to the guitar.
struct FactoryPreset
{
    const char* name; const char* cat; const char* desc;
    float peak, cgain, tube, emph, cmix; int limit;
    float eq[7]; float color;
    int type; float time, pre, tone, rmix, lowcut, width, duck; int mode;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> p = {
        { "VHS WARM TAPE",       "TAPE & VHS",        "CHAUD, AIGUS ARRONDIS",      0.35f, 3.00f, 0.50f, 0.30f, 1.00f, 0, { 1, 1, 0, 0, -1, -2, -3 }, 0.60f, 1, 1.00f, 0.20f, 0.30f, 0.20f, 60, 0.50f, 0.20f, 2 },
        { "REWIND DARK HALL",    "TAPE & VHS",        "SOMBRE ET FEUTRE, HALL",     0.30f, 2.50f, 0.40f, 0.20f, 1.00f, 0, { 1, 1, 0, -1, -1, -2, -4 }, 0.50f, 0, 3.50f, 0.40f, 0.10f, 0.32f, 90, 0.70f, 0.30f, 2 },
        { "TRACKING LO-FI ROOM", "TAPE & VHS",        "LO-FI, MEDIUMS, BANDE USEE", 0.45f, 4.00f, 0.60f, 0.00f, 1.00f, 0, { -6, -2, 2, 3, 1, -4, -8 }, 0.80f, 1, 0.80f, 0.10f, 0.25f, 0.22f, 150, 0.30f, 0.10f, 2 },
        { "CAMCORDER MONO",      "TAPE & VHS",        "MINI HP, ETROIT ET MONO",    0.50f, 4.00f, 0.50f, 0.00f, 1.00f, 0, { -10, -6, 2, 5, 3, -6, -12 }, 0.70f, 4, 0.90f, 0.15f, 0.30f, 0.25f, 250, 0.00f, 0.00f, 2 },
        { "MIXTAPE GLUE",        "TAPE & VHS",        "COMPRESSE ET SOUDE",         0.50f, 4.50f, 0.40f, 0.20f, 1.00f, 0, { 0, 1, 0, 0, 0, 0, -1 }, 0.50f, 1, 0.70f, 0.10f, 0.40f, 0.12f, 80, 0.50f, 0.30f, 2 },
        { "PAUSE BUTTON SLAP",   "TAPE & VHS",        "ECHO COURT + BANDE",         0.30f, 2.00f, 0.35f, 0.00f, 1.00f, 0, { 0, 0, 0, 1, 1, -1, -2 }, 0.40f, 4, 1.50f, 0.50f, 0.40f, 0.30f, 100, 0.60f, 0.20f, 2 },
        { "SHOEGAZE WALL",       "SHOEGAZE & DREAM",  "MUR DE SON, ENORME",         0.40f, 3.00f, 0.40f, 0.00f, 0.80f, 0, { 1, 1, -1, -1, 0, 1, 1 }, 0.40f, 0, 8.00f, 0.60f, 0.65f, 0.50f, 150, 0.95f, 0.50f, 0 },
        { "SHOEGAZE TAPE WASH",  "SHOEGAZE & DREAM",  "NAPPE FLOUE ET CHAUDE",      0.40f, 3.00f, 0.50f, 0.20f, 0.80f, 0, { 1, 1, 0, -1, 0, -1, -2 }, 0.50f, 0, 12.00f, 0.50f, 0.30f, 0.55f, 120, 0.90f, 0.45f, 2 },
        { "DREAM POP SHIMMER",   "SHOEGAZE & DREAM",  "BRILLANT, AERIEN, LONG",     0.30f, 2.00f, 0.20f, 0.30f, 1.00f, 0, { -1, 0, -1, 0, 1, 2, 3 }, 0.20f, 3, 6.00f, 0.35f, 1.00f, 0.40f, 200, 0.90f, 0.35f, 1 },
        { "SLOWCORE FOG",        "SHOEGAZE & DREAM",  "BROUILLARD SOMBRE ET LENT",  0.30f, 2.00f, 0.40f, -0.20f, 1.00f, 0, { 1, 1, 0, -1, -1, -1, -2 }, 0.50f, 0, 9.00f, 0.50f, 0.05f, 0.42f, 100, 0.80f, 0.25f, 0 },
        { "REVERSE MEMORY",      "SHOEGAZE & DREAM",  "REVERBE A L'ENVERS",         0.30f, 2.00f, 0.30f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 1, 1, 0 }, 0.30f, 6, 0.80f, 0.00f, 0.60f, 0.45f, 120, 0.75f, 0.00f, 0 },
        { "NIGHT DRIVE AMBIENT", "SHOEGAZE & DREAM",  "AMBIANCE 20 S QUI RESPIRE",  0.35f, 2.50f, 0.30f, 0.20f, 1.00f, 0, { 0, 0, -1, 0, 0, 1, 1 }, 0.30f, 0, 20.00f, 0.40f, 0.55f, 0.45f, 150, 0.90f, 0.75f, 1 },
        { "FAT CLEAN 93",        "TEINTES GUITARE",   "CLEAN GRAS ET ROND",         0.40f, 3.00f, 0.60f, -0.40f, 1.00f, 0, { 2, 3, 1, -1, 0, -1, -1 }, 0.70f, 1, 1.00f, 0.15f, 0.45f, 0.15f, 60, 0.50f, 0.20f, 0 },
        { "BRIGHT JANGLE",       "TEINTES GUITARE",   "CLAIR, CRISTALLIN",          0.45f, 3.50f, 0.20f, 0.50f, 1.00f, 0, { -3, -1, -1, 1, 3, 4, 3 }, 0.15f, 3, 1.40f, 0.20f, 0.80f, 0.18f, 150, 0.60f, 0.25f, 1 },
        { "GRUNGE THICK",        "TEINTES GUITARE",   "DISTO EPAISSE, MEDIUMS",     0.45f, 3.50f, 0.60f, -0.60f, 0.90f, 0, { 1, 2, 3, 1, -1, -2, -3 }, 0.60f, 1, 0.90f, 0.10f, 0.35f, 0.10f, 100, 0.50f, 0.40f, 0 },
        { "SCOOPED 90S METAL",   "TEINTES GUITARE",   "MEDIUMS CREUSES",            0.40f, 3.00f, 0.30f, 0.00f, 1.00f, 0, { 3, 2, -4, -5, -1, 2, 1 }, 0.30f, 1, 0.60f, 0.10f, 0.50f, 0.08f, 90, 0.50f, 0.60f, 1 },
        { "SMOOTH LEAD",         "TEINTES GUITARE",   "SOLO LISSE + ESPACE DECALE", 0.55f, 4.50f, 0.45f, 0.70f, 1.00f, 0, { -1, 0, 0, 1, 1, -1, -2 }, 0.40f, 3, 2.40f, 0.50f, 0.50f, 0.28f, 200, 0.70f, 0.55f, 1 },
        { "TIGHT RIFF",          "TEINTES GUITARE",   "SERRE, PRECIS, SEC",         0.40f, 3.00f, 0.35f, -0.20f, 1.00f, 0, { -2, 1, 1, 0, 1, 0, -1 }, 0.35f, 1, 0.50f, 0.05f, 0.50f, 0.07f, 250, 0.40f, 0.70f, 0 },
        { "TUBE SPARKLE CLEAN",  "TEINTES GUITARE",   "CLEAN BRILLANT + LAMPE",     0.30f, 2.50f, 0.55f, 0.30f, 1.00f, 0, { -1, 0, 0, 0, 2, 3, 2 }, 0.30f, 0, 1.80f, 0.30f, 0.75f, 0.20f, 150, 0.60f, 0.30f, 1 },
        { "BIG 80S PLATE",       "ESPACES 80 / 90",   "PLATE 80S BRILLANTE",        0.30f, 2.00f, 0.30f, 0.20f, 1.00f, 0, { -1, 0, -1, 0, 1, 2, 1 }, 0.25f, 3, 2.50f, 0.40f, 0.80f, 0.30f, 150, 0.70f, 0.20f, 0 },
        { "BRIGHT HALL 89",      "ESPACES 80 / 90",   "HALL CLAIR DE STUDIO",       0.30f, 2.00f, 0.30f, 0.00f, 1.00f, 0, { 0, 0, -1, 0, 1, 1, 1 }, 0.30f, 0, 2.80f, 0.40f, 0.75f, 0.30f, 120, 0.65f, 0.20f, 0 },
        { "SNARE GATE 87",       "ESPACES 80 / 90",   "REVERBE COUPEE NETTE",       0.30f, 2.00f, 0.30f, 0.00f, 1.00f, 0, { 0, 1, 0, 0, 1, 0, 0 }, 0.30f, 5, 3.00f, 0.10f, 0.60f, 0.35f, 80, 0.60f, 0.00f, 0 },
        { "SMALL STUDIO ROOM",   "ESPACES 80 / 90",   "PETITE PIECE NATURELLE",     0.25f, 1.50f, 0.25f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.30f, 1, 0.90f, 0.15f, 0.55f, 0.20f, 80, 0.50f, 0.10f, 0 },
        { "DARK CATHEDRAL",      "ESPACES 80 / 90",   "GRANDE NEF SOMBRE",          0.30f, 2.00f, 0.35f, -0.20f, 1.00f, 0, { 1, 1, 0, -1, -1, -1, -2 }, 0.45f, 0, 7.00f, 0.60f, 0.20f, 0.35f, 100, 0.80f, 0.30f, 0 },
        { "CLEAN HI-FI HALL",    "ESPACES 80 / 90",   "HALL PROPRE, SANS GRAIN",    0.25f, 1.50f, 0.20f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.20f, 0, 2.50f, 0.25f, 0.60f, 0.28f, 100, 0.60f, 0.15f, 1 },
        { "TAPE ONLY",           "SANS REVERBE",      "BANDE SEULE, SANS ESPACE",   0.30f, 2.00f, 0.30f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.30f, 0, 2.60f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 2 },
        { "TUBE WARMTH ONLY",    "SANS REVERBE",      "CHALEUR LAMPE SEULE",        0.30f, 2.00f, 0.75f, 0.00f, 1.00f, 0, { 1, 1, 0, 0, 0, 0, -1 }, 0.30f, 0, 2.60f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "SMOOTH LEVELER",      "SANS REVERBE",      "NIVELLE EN DOUCEUR",         0.55f, 5.00f, 0.25f, 0.60f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.20f, 0, 2.60f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "IRON COLOR ONLY",     "SANS REVERBE",      "TRANSFO: POIDS + DOUCEUR",   0.20f, 1.00f, 0.20f, 0.00f, 1.00f, 0, { 1, 1, 0, 0, 0, 0, 0 }, 0.90f, 0, 2.60f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "PARALLEL SQUASH",     "SANS REVERBE",      "COMPRESSION PARALLELE",      0.80f, 6.00f, 0.40f, -0.30f, 0.50f, 1, { 0, 0, 0, 0, 0, 0, 0 }, 0.30f, 0, 2.60f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        // ---------------- ROM 1985: the rack's own factory programs (reverbs only), its colour stages off, mix 35 % ----------------
        { "REV 1 HALL",          "ROM 1985 (RACK)",   "PROG 1: HALL D'ORIGINE",     0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 0, 2.60f, 0.40f, 0.56f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "REV 2 ROOM",          "ROM 1985 (RACK)",   "PROG 2: ROOM D'ORIGINE",     0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 1, 1.50f, 0.30f, 0.67f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "REV 3 VOCAL",         "ROM 1985 (RACK)",   "PROG 3: VOCAL D'ORIGINE",    0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 2, 2.40f, 0.90f, 0.44f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "REV 4 PLATE",         "ROM 1985 (RACK)",   "PROG 4: PLATE D'ORIGINE",    0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 3, 1.80f, 0.20f, 0.67f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "EARLY REF 1",         "ROM 1985 (RACK)",   "PROG 5: PREMIERS ECHOS",     0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 4, 1.20f, 0.20f, 0.56f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "EARLY REF 2",         "ROM 1985 (RACK)",   "PROG 6: ECHOS DENSES",       0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 4, 3.50f, 0.10f, 0.56f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "GATE REVERB",         "ROM 1985 (RACK)",   "PROG 16: REVERBE COUPEE",    0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 5, 2.00f, 0.10f, 0.56f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "REVERSE GATE",        "ROM 1985 (RACK)",   "PROG 17: A L'ENVERS COUPEE", 0.00f, 0.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 6, 2.00f, 0.10f, 0.56f, 0.35f, 20, 0.50f, 0.00f, 0 },
        { "COMPRESSOR",          "ROM 1985 (RACK)",   "PROG 19: COMPRESSEUR SEUL",  0.55f, 3.00f, 0.00f, 0.00f, 1.00f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.00f, 0, 2.60f, 0.40f, 0.55f, 0.00f, 20, 0.50f, 0.00f, 0 },
    };
    return p;
}
