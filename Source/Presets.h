#pragma once
#include <vector>

// Factory programs. type: 0 HALL 1 ROOM 2 VOCAL 3 PLATE 4 EARLY 5 GATE 6 REVERSE ; mode: 0 VINTAGE 1 CLEAN 2 DIRTY
// eq = 60 / 150 / 400 / 1k / 2.5k / 6k / 12k in dB. Pre-delay is a fraction of the mode's range (VINTAGE 50 ms, CLEAN 500 ms, DIRTY 2 s).
struct FactoryPreset
{
    const char* name; const char* cat;
    float peak, cgain, tube, emph, cmix; int limit;
    float eq[7]; float color;
    int type; float time, pre, tone, rmix, lowcut, width, duck; int mode;
};

inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> p = {
        // ---------------- VINTAGE SPACES : the 16-bit / 31.25 kHz / 12 kHz machine sound ----------------
        { "DEEP NIGHT HALL",     "VINTAGE SPACES", 0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 0, -1, 0, 1, 1, 0 }, 0.35f, 0, 2.6f, 0.40f, 0.55f, 0.28f, 90, 0.55f, 0.15f, 0 },
        { "MIDNIGHT ROOM",       "VINTAGE SPACES", 0.25f, 1.5f, 0.25f, 0.0f, 1.0f, 0, { 0, 1, 0, 0, 0, 1, 0 }, 0.30f, 1, 1.1f, 0.20f, 0.60f, 0.22f, 80, 0.50f, 0.10f, 0 },
        { "80S BRIGHT PLATE",    "VINTAGE SPACES", 0.30f, 2.0f, 0.20f, 0.2f, 1.0f, 0, { -1, 0, -1, 0, 1, 2, 1 }, 0.25f, 3, 1.8f, 0.30f, 0.80f, 0.25f, 120, 0.60f, 0.20f, 0 },
        { "DARK PLATE",          "VINTAGE SPACES", 0.35f, 2.5f, 0.40f, -0.2f, 1.0f, 0, { 1, 1, 0, -1, 0, 0, -1 }, 0.55f, 3, 3.0f, 0.30f, 0.35f, 0.30f, 100, 0.55f, 0.20f, 0 },
        { "VOCAL GLOW",          "VINTAGE SPACES", 0.30f, 2.0f, 0.30f, 0.3f, 1.0f, 0, { -1, 0, -1, 1, 2, 1, 0 }, 0.30f, 2, 2.2f, 0.50f, 0.60f, 0.25f, 150, 0.50f, 0.25f, 0 },
        { "CLEAN GUITAR SPACE",  "VINTAGE SPACES", 0.35f, 2.5f, 0.35f, 0.2f, 1.0f, 0, { -1, 0, -1, 0, 1, 1, 1 }, 0.35f, 0, 3.2f, 0.60f, 0.50f, 0.35f, 120, 0.65f, 0.30f, 0 },
        { "HEAVY RIFF AIR",      "VINTAGE SPACES", 0.40f, 3.0f, 0.40f, -0.1f, 0.8f, 0, { 1, 0, -2, 0, 1, 0, -1 }, 0.45f, 1, 1.4f, 0.30f, 0.45f, 0.15f, 200, 0.60f, 0.55f, 0 },
        { "WALL OF NIGHT",       "VINTAGE SPACES", 0.45f, 3.5f, 0.45f, 0.0f, 0.8f, 0, { 1, 1, -1, -1, 0, 1, 0 }, 0.50f, 0, 6.0f, 0.70f, 0.45f, 0.40f, 150, 0.80f, 0.45f, 0 },
        { "SNARE GATE 85",       "VINTAGE SPACES", 0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 1, 0, 0, 1, 0, 0 }, 0.30f, 5, 3.0f, 0.10f, 0.60f, 0.35f, 80, 0.60f, 0.00f, 0 },
        { "FLAT GATE",           "VINTAGE SPACES", 0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.30f, 5, 99.0f, 0.00f, 0.60f, 0.35f, 80, 0.70f, 0.00f, 0 },
        { "REVERSE TIDE",        "VINTAGE SPACES", 0.25f, 1.5f, 0.25f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 1, 0 }, 0.30f, 6, 0.6f, 0.00f, 0.60f, 0.45f, 100, 0.70f, 0.00f, 0 },
        { "SLAP ROOM",           "VINTAGE SPACES", 0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 1, 0, 0 }, 0.30f, 4, 1.0f, 0.20f, 0.60f, 0.25f, 100, 0.50f, 0.10f, 0 },
        { "WIDE REFLECTIONS",    "VINTAGE SPACES", 0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 1, 1 }, 0.30f, 4, 3.0f, 0.30f, 0.60f, 0.30f, 100, 0.90f, 0.15f, 0 },
        { "SMALL BOOTH",         "VINTAGE SPACES", 0.25f, 1.5f, 0.25f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.25f, 1, 0.5f, 0.05f, 0.70f, 0.18f, 80, 0.40f, 0.00f, 0 },
        // ---------------- CLEAN SPACES : same algorithms, full bandwidth ----------------
        { "CLEAN HALL",          "CLEAN SPACES",   0.25f, 1.5f, 0.20f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 1, 1 }, 0.20f, 0, 3.0f, 0.12f, 0.70f, 0.28f, 80, 0.60f, 0.15f, 1 },
        { "SHOEGAZE WASH",       "CLEAN SPACES",   0.40f, 3.0f, 0.40f, 0.2f, 1.0f, 0, { 0, 1, 0, -1, 0, 1, 1 }, 0.40f, 0, 12.0f, 0.35f, 0.50f, 0.50f, 150, 0.90f, 0.20f, 1 },
        { "AMBIENT 30 SEC",      "CLEAN SPACES",   0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.30f, 0, 30.0f, 0.30f, 0.45f, 0.45f, 120, 0.90f, 0.10f, 1 },
        { "AIRY PLATE",          "CLEAN SPACES",   0.25f, 1.5f, 0.20f, 0.3f, 1.0f, 0, { -1, 0, -1, 0, 1, 2, 2 }, 0.15f, 3, 2.0f, 0.10f, 0.85f, 0.25f, 150, 0.70f, 0.20f, 1 },
        { "LONG PRE-DELAY",      "CLEAN SPACES",   0.30f, 2.0f, 0.30f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.30f, 0, 4.0f, 0.55f, 0.55f, 0.35f, 120, 0.70f, 0.30f, 1 },
        // ---------------- DIRTY SPACES : crushed, saturated, infinite ----------------
        { "BROKEN TAPE SPACE",   "DIRTY SPACES",   0.45f, 3.0f, 0.60f, 0.0f, 1.0f, 0, { 1, 1, 0, 0, 0, -1, -2 }, 0.60f, 0, 5.0f, 0.30f, 0.45f, 0.35f, 120, 0.60f, 0.20f, 2 },
        { "INFINITE DRONE",      "DIRTY SPACES",   0.40f, 2.5f, 0.50f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 0, -1 }, 0.50f, 0, 99.0f, 0.30f, 0.45f, 0.45f, 150, 0.90f, 0.40f, 2 },
        { "CRUSHED ROOM",        "DIRTY SPACES",   0.50f, 3.5f, 0.60f, -0.2f, 1.0f, 0, { 1, 0, -1, 0, 1, 0, -1 }, 0.55f, 1, 1.2f, 0.10f, 0.50f, 0.30f, 100, 0.50f, 0.20f, 2 },
        { "ONE SECOND LATER",    "DIRTY SPACES",   0.35f, 2.0f, 0.40f, 0.0f, 1.0f, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0.40f, 0, 4.0f, 0.70f, 0.50f, 0.35f, 120, 0.70f, 0.40f, 2 },
        // ---------------- TONE ONLY : compressor + EQ colour, no reverb ----------------
        { "WARM GLUE",           "TONE ONLY",      0.35f, 2.5f, 0.40f, 0.0f, 1.0f, 0, { 1, 0, 0, 0, 0, 0, 0 }, 0.50f, 0, 2.6f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "PARALLEL PUNCH",      "TONE ONLY",      0.65f, 6.0f, 0.35f, -0.3f, 0.5f, 0, { 1, 0, -1, 0, 1, 0, 0 }, 0.35f, 0, 2.6f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "VELVET LEVELER",      "TONE ONLY",      0.50f, 4.0f, 0.30f, 0.6f, 1.0f, 0, { 0, 0, 0, 0, -1, -1, 0 }, 0.45f, 0, 2.6f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "90S TUBE GRIT",       "TONE ONLY",      0.45f, 3.0f, 0.80f, 0.0f, 1.0f, 0, { 0, 1, 1, 0, 1, 0, -1 }, 0.70f, 0, 2.6f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
        { "LIMITED WALL",        "TONE ONLY",      0.60f, 5.0f, 0.40f, 0.0f, 1.0f, 1, { 1, 0, -1, 0, 1, 1, 0 }, 0.40f, 0, 2.6f, 0.30f, 0.55f, 0.00f, 90, 0.50f, 0.00f, 0 },
    };
    return p;
}
