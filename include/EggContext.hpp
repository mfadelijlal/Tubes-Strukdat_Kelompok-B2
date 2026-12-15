#pragma once

#include "imgui.h"

// Data yang dibutuhkan sebuah egg untuk menggambar dirinya sendiri.
// elapsed = detik sejak egg dipicu, now = ImGui::GetTime().
struct EggContext {
    ImDrawList* draw = nullptr;
    ImVec2 pos = ImVec2(0.0f, 0.0f);
    ImVec2 size = ImVec2(0.0f, 0.0f);
    double elapsed = 0.0;
    double now = 0.0;
    bool enterPressed = false;
};
