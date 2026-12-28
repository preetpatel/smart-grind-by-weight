#pragma once
#include <lvgl.h>
#include "../../controllers/grind_fault.h"

/**
 * Shown when a grind stops before it finishes: what happened, how much coffee
 * landed and what to do next. The grind button sits below it as the dismiss.
 */
class FaultScreen {
private:
    lv_obj_t* screen = nullptr;
    lv_obj_t* title_label = nullptr;
    lv_obj_t* detail_label = nullptr;
    bool visible = false;

public:
    void create();
    void show();
    void hide();
    void set_fault(GrindFault fault, float landed_g);

    bool is_visible() const { return visible; }
    lv_obj_t* get_screen() const { return screen; }
};
