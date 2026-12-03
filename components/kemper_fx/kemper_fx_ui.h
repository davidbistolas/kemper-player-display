// LVGL glue: style a configurable-slot button from a Kemper effect type.
// Call it only from the LVGL task, or while holding lv_lock().
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

// On: full category colour, contrasting label.
// Off: dark fill with a category-coloured border and a dimmed label, so you can
// still tell what's in the slot.
// Empty: blank, a little lighter than the panel.
// Creates the button's label on first use, because SquareLine generates the
// slot buttons without one.
void kfx_ui_style_slot(lv_obj_t *btn, uint16_t type, bool on);

#ifdef __cplusplus
}
#endif
