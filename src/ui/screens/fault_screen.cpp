#include "fault_screen.h"
#include "../../config/constants.h"
#include "../ui_helpers.h"

namespace {
    // The grind button's top edge is at 346.
    constexpr lv_coord_t kScreenHeight = 340;
    // Clears the status icon row, which stays on top of every screen.
    constexpr lv_coord_t kTopPadding = 48;
    constexpr lv_coord_t kSidePadding = 16;
    constexpr lv_coord_t kTextWidth = HW_DISPLAY_WIDTH_PX - 2 * kSidePadding;

    lv_obj_t* create_wrapped_label(lv_obj_t* parent, const lv_font_t* font, uint32_t color) {
        lv_obj_t* label = lv_label_create(parent);
        lv_label_set_text(label, "");
        lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(label, kTextWidth);
        lv_obj_set_style_text_font(label, font, 0);
        lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
        return label;
    }
}

void FaultScreen::create() {
    screen = lv_obj_create(lv_scr_act());
    lv_obj_set_size(screen, LV_PCT(100), kScreenHeight);
    lv_obj_align(screen, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_pad_top(screen, kTopPadding, 0);
    lv_obj_set_style_pad_hor(screen, kSidePadding, 0);
    lv_obj_set_style_pad_row(screen, 14, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_layout(screen, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);

    title_label = create_wrapped_label(screen, &lv_font_montserrat_36, THEME_COLOR_WARNING);
    detail_label = create_wrapped_label(screen, &lv_font_montserrat_24, THEME_COLOR_TEXT_PRIMARY);

    hide();
}

void FaultScreen::show() {
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_HIDDEN);
    visible = true;
}

void FaultScreen::hide() {
    lv_obj_add_flag(screen, LV_OBJ_FLAG_HIDDEN);
    visible = false;
}

void FaultScreen::set_fault(GrindFault fault, float landed_g) {
    char detail[128];
    format_grind_fault_detail(detail, sizeof(detail), fault, landed_g);
    set_label_text_if_changed(title_label, grind_fault_title(fault));
    set_label_text_if_changed(detail_label, detail);
}
