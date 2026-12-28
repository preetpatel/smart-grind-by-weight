#include "purge_confirm_screen.h"
#include <cstring>
#include "../ui_helpers.h"

namespace {
    // Stops short of the buttons, which this screen would otherwise cover.
    constexpr lv_coord_t kScreenHeight = 340;
    constexpr lv_coord_t kTopPadding = 48;  // Status icon row
    constexpr lv_coord_t kSidePadding = 16;
    constexpr lv_coord_t kTextWidth = HW_DISPLAY_WIDTH_PX - 2 * kSidePadding;
}

void PurgeConfirmScreen::create() {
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

    title_label = lv_label_create(screen);
    lv_label_set_text(title_label, "Empty the cup?");
    lv_label_set_long_mode(title_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(title_label, kTextWidth);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(THEME_COLOR_TEXT_PRIMARY), 0);

    message_label = lv_label_create(screen);
    lv_label_set_text(message_label, "");
    lv_label_set_long_mode(message_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(message_label, kTextWidth);
    lv_obj_set_style_text_font(message_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(message_label, lv_color_hex(THEME_COLOR_TEXT_SECONDARY), 0);

    // No buttons here: GrindingUIController::update_button_layout() reuses the
    // grind button (cancel) and pulse button (continue) below this screen.

    message[0] = '\0';
    cup_present = true;
    visible = false;
    lv_obj_add_flag(screen, LV_OBJ_FLAG_HIDDEN);
}

void PurgeConfirmScreen::show() {
    cup_present = true;
    refresh_message();
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(screen);  // Bring to front, above all other UI elements
    visible = true;
}

void PurgeConfirmScreen::hide() {
    lv_obj_add_flag(screen, LV_OBJ_FLAG_HIDDEN);
    visible = false;
}

void PurgeConfirmScreen::set_message(const char* text) {
    if (!text) return;
    strncpy(message, text, sizeof(message) - 1);
    message[sizeof(message) - 1] = '\0';
    refresh_message();
}

void PurgeConfirmScreen::set_cup_present(bool present) {
    if (present == cup_present) return;
    cup_present = present;
    refresh_message();
}

void PurgeConfirmScreen::refresh_message() {
    set_label_text_if_changed(message_label,
                              cup_present ? message : "Put the cup back to go on.");
}
