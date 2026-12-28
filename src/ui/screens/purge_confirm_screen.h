#pragma once
#include <lvgl.h>
#include "../../config/constants.h"

/**
 * Pause after the purge run: old grounds are in the cup, and the user decides
 * whether to throw them out. Whether to ask at all is a Grind Settings choice.
 */
class PurgeConfirmScreen {
private:
    lv_obj_t* screen;
    lv_obj_t* title_label;
    lv_obj_t* message_label;
    char message[96];
    bool cup_present;
    bool visible;

    void refresh_message();

public:
    void create();
    void show();
    void hide();
    void set_message(const char* text);
    // Swaps the message for a prompt to return the cup while it is off the scale.
    void set_cup_present(bool present);

    bool is_visible() const { return visible; }
    bool is_cup_present() const { return cup_present; }
    lv_obj_t* get_screen() const { return screen; }
};
