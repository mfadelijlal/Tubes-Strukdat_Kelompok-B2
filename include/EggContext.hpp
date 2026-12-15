#pragma once

#include "imgui.h"


struct EggContext {
    ImDrawList* draw = nullptr;
    ImVec2 pos = ImVec2(0.0f, 0.0f);
    ImVec2 size = ImVec2(0.0f, 0.0f);
    double elapsed = 0.0;
    double now = 0.0;
    bool enterPressed = false;
};
