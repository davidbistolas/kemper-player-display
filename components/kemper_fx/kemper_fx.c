#include "kemper_fx.h"

#include <stddef.h>

#define R  KFX_CAT_RED
#define O  KFX_CAT_ORANGE
#define Y  KFX_CAT_YELLOW
#define G  KFX_CAT_GREEN
#define LG KFX_CAT_LIGHT_GREEN
#define C  KFX_CAT_CYAN
#define B  KFX_CAT_BLUE
#define P  KFX_CAT_PURPLE
#define PK KFX_CAT_PINK
#define W  KFX_CAT_WHITE

// Kemper MIDI spec 14.2, Appendix B. Sorted by type value.
// Entries marked "assumed" aren't in the colour list the project owner gave;
// they're best guesses. Change them here.
static const kfx_info_t k_table[] = {
    {   0, "empty",                "",     KFX_CAT_EMPTY },
    {   1, "Wah Wah",              "Wah",  O },
    {   2, "Wah Low Pass",         "WLP",  O },
    {   3, "Wah High Pass",        "WHP",  O },
    {   4, "Wah Vowel Filter",     "Vowl", O },
    {   6, "Wah Phaser",           "WPhs", O },  // assumed: wah, not phaser
    {   7, "Wah Flanger",          "WFlg", O },  // assumed: wah, not flanger
    {   8, "Wah Rate Reducer",     "WRR",  O },
    {   9, "Wah Ring Modulator",   "Ring", O },
    {  10, "Wah Freq Shifter",     "WFrq", O },
    {  11, "Pedal Pitch",          "PPit", W },  // assumed: pitch shifter
    {  12, "Wah Formant Shifter",  "Frmt", O },
    {  13, "Pedal Vinyl Stop",     "Vnyl", W },  // assumed: pitch shifter
    {  17, "Bit Shaper",           "Bit",  R },
    {  18, "Octa Shaper",          "Octa", R },
    {  19, "Soft Shaper",          "Soft", R },
    {  20, "Hard Shaper",          "Hard", R },
    {  21, "Wave Shaper",          "Wave", R },
    {  32, "Kemper Drive",         "KDrv", R },
    {  33, "Green Scream",         "Grn",  R },
    {  34, "Plus DS",              "+DS",  R },
    {  35, "One DS",               "1DS",  R },
    {  36, "Muffin",               "Muff", R },
    {  37, "Mouse",                "Mous", R },
    {  38, "Kemper Fuzz",          "Fuzz", R },
    {  39, "Metal DS",             "MDS",  R },
    {  42, "Full OC",              "FOC",  R },
    {  49, "Compressor",           "Comp", C },
    {  50, "Auto Swell",           "Swel", C },  // assumed: dynamics
    {  51, "Compressor Sidechain", "CmSC", C },
    {  57, "Noise Gate 2:1",       "Gt2",  C },
    {  58, "Noise Gate 4:1",       "Gt4",  C },
    {  64, "Space",                "Spce", G },
    {  65, "Vintage Chorus",       "VCh",  B },
    {  66, "Hyper Chorus",         "HCh",  B },
    {  67, "Air Chorus",           "ACh",  B },
    {  68, "Vibrato",              "Vib",  B },
    {  69, "Rotary Speaker",       "Rot",  B },  // assumed: modulation
    {  70, "Tube Bias Tremolo",    "Trem", B },  // assumed: modulation
    {  71, "Micro Pitch",          "uPit", B },
    {  75, "Photocell Tremolo",    "PTrm", B },  // assumed: modulation
    {  76, "Harmonic Tremolo",     "HTrm", B },  // assumed: modulation
    {  77, "Pulse Slicer",         "Slcr", B },  // assumed: modulation ("Pulse Sliver" in spec)
    {  78, "Saw Slicer",           "SSlc", B },  // assumed: modulation
    {  79, "Pulse Autopanner",     "Pan",  B },  // assumed: modulation
    {  80, "Saw Autopanner",       "SPan", B },  // assumed: modulation
    {  81, "Phaser",               "Phs",  P },
    {  82, "Phaser Vibe",          "Vibe", P },
    {  83, "Phaser Oneway",        "Ph1",  P },
    {  89, "Flanger",              "Flg",  P },
    {  91, "Flanger Oneway",       "Fl1",  P },
    {  97, "Graphic Equalizer",    "GEQ",  Y },
    {  98, "Studio Equalizer",     "SEQ",  Y },
    {  99, "Metal Equalizer",      "MEQ",  Y },
    { 100, "Acoustic Simulator",   "Acou", Y },  // assumed: EQ-like
    { 101, "Stereo Widener",       "Wide", B },  // assumed: modulation
    { 102, "Phase Widener",        "PWid", B },  // assumed: modulation
    { 103, "Delay Widener",        "DWid", B },  // assumed: modulation
    { 104, "Double Tracker",       "Dbl",  B },  // assumed: modulation
    { 113, "Treble Booster",       "TBst", R },
    { 114, "Lead Booster",         "LBst", R },
    { 115, "Pure Booster",         "Bst",  R },
    { 116, "Wah Pedal Booster",    "WBst", R },  // assumed: booster
    { 121, "Loop Mono",            "Loop", PK },
    { 122, "Loop Stereo",          "LpSt", PK },
    { 123, "Loop Distortion",      "LpD",  PK },
    { 129, "Transpose",            "Trsp", W },
    { 130, "Chromatic Pitch",      "Chrm", W },
    { 131, "Harmonic Pitch",       "Harm", W },
    { 132, "Analog Octaver",       "Oct",  W },  // assumed: pitch shifter
    { 137, "Dual Chromatic",       "DChr", W },
    { 138, "Dual Harmonic",        "DHrm", W },
    { 139, "Dual Crystal",         "DCry", W },
    { 140, "Dual Loop Pitch",      "DLpP", W },
    { 145, "Legacy Delay",         "LDly", G },
    { 146, "Single Delay",         "Dly",  G },
    { 147, "Dual Delay",           "DDly", G },
    { 148, "Two Tap Delay",        "2Tap", G },
    { 149, "Serial TwoTap Delay",  "S2T",  G },
    { 150, "Crystal Delay",        "CDly", LG },
    { 151, "Loop Pitch Delay",     "LPD",  LG },
    { 152, "Freq Shifter Delay",   "FSD",  LG },  // assumed: pitch-shifter delay
    { 161, "Rhythm Delay",         "RDly", G },
    { 162, "Melody Chromatic",     "MChr", LG },
    { 163, "Melody Harmonic",      "MHrm", LG },
    { 164, "Quad Delay",           "QDly", G },
    { 165, "Quad Chromatic",       "QChr", LG },
    { 166, "Quad Harmonic",        "QHrm", LG },
    { 177, "Legacy Reverb",        "LRev", G },
    { 178, "Natural Reverb",       "NRev", G },
    { 179, "Easy Reverb",          "ERev", G },
    { 180, "Echo Reverb",          "EcRv", G },
    { 181, "Cirrus Reverb",        "Cirr", G },
    { 182, "Formant Reverb",       "FRev", G },
    { 183, "Ionosphere Reverb",    "Iono", G },
    { 193, "Spring Reverb",        "Sprg", G },
};

static const kfx_info_t k_unknown = { 0xFFFF, "unknown", "?", KFX_CAT_UNKNOWN };

const kfx_info_t *kfx_lookup(uint16_t type)
{
    size_t lo = 0, hi = sizeof(k_table) / sizeof(k_table[0]);
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (k_table[mid].type == type) return &k_table[mid];
        if (k_table[mid].type < type) lo = mid + 1; else hi = mid;
    }
    return &k_unknown;
}

static const uint32_t k_fill[KFX_CAT_COUNT] = {
    [KFX_CAT_EMPTY]       = 0x1A1F5C,  // a touch lighter than the 0x080C48 panel
    [KFX_CAT_UNKNOWN]     = 0x606060,
    [KFX_CAT_RED]         = 0xE02020,
    [KFX_CAT_ORANGE]      = 0xFF8C00,
    [KFX_CAT_YELLOW]      = 0xFFD700,
    [KFX_CAT_GREEN]       = 0x1FA82F,
    [KFX_CAT_LIGHT_GREEN] = 0x90EE90,
    [KFX_CAT_CYAN]        = 0x00D0E0,
    [KFX_CAT_BLUE]        = 0x2F6BFF,
    [KFX_CAT_PURPLE]      = 0x9B40E0,
    [KFX_CAT_PINK]        = 0xFF69B4,
    [KFX_CAT_WHITE]       = 0xFFFFFF,
};

uint32_t kfx_cat_rgb(kfx_cat_t cat)
{
    return (unsigned)cat < KFX_CAT_COUNT ? k_fill[cat] : k_fill[KFX_CAT_UNKNOWN];
}

uint32_t kfx_cat_text_rgb(kfx_cat_t cat)
{
    switch (cat) {
    case KFX_CAT_ORANGE: case KFX_CAT_YELLOW: case KFX_CAT_LIGHT_GREEN:
    case KFX_CAT_CYAN:   case KFX_CAT_PINK:   case KFX_CAT_WHITE:
        return 0x000000;
    default:
        return 0xFFFFFF;
    }
}
