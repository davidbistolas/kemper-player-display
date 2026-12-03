#include "kemper_fx_ui.h"
#include "kemper_fx.h"

#define OFF_FILL_MIX   56   // 0..255: how much category colour shows in the off fill
#define OFF_TEXT_RGB   0x9A9A9A

static const lv_style_selector_t SEL = (lv_style_selector_t)LV_PART_MAIN | LV_STATE_DEFAULT;

static lv_obj_t *slot_label(lv_obj_t *btn)
{
    lv_obj_t *lbl = lv_obj_get_child(btn, 0);
    if (lbl == NULL || !lv_obj_check_type(lbl, &lv_label_class)) {
        lbl = lv_label_create(btn);
        lv_obj_set_align(lbl, LV_ALIGN_CENTER);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, SEL);  // same as the fixed buttons
    }
    return lbl;
}

void kfx_ui_style_slot(lv_obj_t *btn, uint16_t type, bool on)
{
    const kfx_info_t *fx = kfx_lookup(type);
    lv_color_t cat = lv_color_hex(kfx_cat_rgb(fx->cat));
    lv_obj_t *lbl = slot_label(btn);

    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, SEL);
    lv_obj_set_style_border_width(btn, 2, SEL);
    lv_obj_set_style_border_opa(btn, LV_OPA_COVER, SEL);
    lv_obj_set_style_shadow_width(btn, 0, SEL);

    if (fx->cat == KFX_CAT_EMPTY) {
        lv_obj_set_style_bg_color(btn, cat, SEL);
        lv_obj_set_style_border_color(btn, cat, SEL);
        lv_label_set_text(lbl, "");
        return;
    }

    lv_label_set_text(lbl, fx->label);
    lv_obj_set_style_border_color(btn, cat, SEL);

    if (on) {
        lv_obj_set_style_bg_color(btn, cat, SEL);
        lv_obj_set_style_text_color(lbl, lv_color_hex(kfx_cat_text_rgb(fx->cat)), SEL);
    } else {
        lv_obj_set_style_bg_color(btn, lv_color_mix(cat, lv_color_black(), OFF_FILL_MIX), SEL);
        lv_obj_set_style_text_color(lbl, lv_color_hex(OFF_TEXT_RGB), SEL);
    }
}
