// Kemper effect-type table: type value -> name, short label, colour category.
// Pure C, no LVGL, so it can be unit-tested on a host.
// Type values are the 14-bit combined values from address 0 of an effect
// module page (Kemper MIDI spec 14.2, Appendix B).
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    KFX_CAT_EMPTY = 0,     // no effect loaded
    KFX_CAT_UNKNOWN,       // type value not in the 14.2 table
    KFX_CAT_RED,           // distortion, booster, shaper
    KFX_CAT_ORANGE,        // wah
    KFX_CAT_YELLOW,        // equalizer
    KFX_CAT_GREEN,         // delay, reverb, space
    KFX_CAT_LIGHT_GREEN,   // pitch-shifter delay
    KFX_CAT_CYAN,          // compressor, noise gate
    KFX_CAT_BLUE,          // chorus and other modulation
    KFX_CAT_PURPLE,        // phaser, flanger
    KFX_CAT_PINK,          // effect loop
    KFX_CAT_WHITE,         // pitch shifter
    KFX_CAT_COUNT
} kfx_cat_t;

typedef struct {
    uint16_t    type;    // combined 14-bit type value
    const char *name;    // full name, as in the spec
    const char *label;   // <= 4 chars, fits a 40 px button at Montserrat 10
    kfx_cat_t   cat;
} kfx_info_t;

// Look up a type. Never returns NULL: unknown types return a static entry
// with cat = KFX_CAT_UNKNOWN and label "?".
const kfx_info_t *kfx_lookup(uint16_t type);

// Fill colour for a category, as 0xRRGGBB.
uint32_t kfx_cat_rgb(kfx_cat_t cat);

// Text colour that stays readable on kfx_cat_rgb(cat), as 0xRRGGBB.
uint32_t kfx_cat_text_rgb(kfx_cat_t cat);

// Combine the two 7-bit bytes of a reply into the 14-bit value.
static inline uint16_t kfx_u14(uint8_t msb, uint8_t lsb)
{
    return (uint16_t)(((msb & 0x7F) << 7) | (lsb & 0x7F));
}

#ifdef __cplusplus
}
#endif
