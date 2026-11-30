#pragma once

#include "../libs/imgui/imgui.h"

class ThemeHelper {
public:
    static void applyProgrammerTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 0.0f;
        style.FrameRounding = 0.0f;
        style.FrameBorderSize = 1.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.02f, 0.04f, 0.02f, 1.00f); // Hitam pekat
        colors[ImGuiCol_Text]           = ImVec4(0.00f, 1.00f, 0.20f, 1.00f); // Hijau fosfor
        colors[ImGuiCol_Border]         = ImVec4(0.00f, 0.80f, 0.20f, 0.80f);
        colors[ImGuiCol_FrameBg]        = ImVec4(0.05f, 0.10f, 0.05f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.00f, 0.40f, 0.10f, 1.00f);
        colors[ImGuiCol_ButtonHovered]  = ImVec4(0.00f, 0.70f, 0.20f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.00f, 1.00f, 0.30f, 1.00f);
        colors[ImGuiCol_CheckMark]      = ImVec4(0.00f, 1.00f, 0.20f, 1.00f);
    }

    // Tema 2: Gamers Assemble (Cyberpunk Neon / Retro Arcade)
    static void applyGamerTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 4.0f;
        style.FrameRounding = 3.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.08f, 0.04f, 0.15f, 1.00f); // Ungu gelap
        colors[ImGuiCol_Text]           = ImVec4(0.00f, 0.95f, 1.00f, 1.00f); // Cyan neon

        colors[ImGuiCol_FrameBg]        = ImVec4(0.15f, 0.08f, 0.25f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.80f, 0.00f, 0.45f, 1.00f);
        colors[ImGuiCol_ButtonHovered]  = ImVec4(1.00f, 0.10f, 0.60f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.00f, 0.95f, 1.00f, 1.00f);
        colors[ImGuiCol_CheckMark]      = ImVec4(1.00f, 0.90f, 0.00f, 1.00f); // Kuning neon
    }

    // Tema 3: Jaksel Overthinking (Soft Pastel Aesthetic)
    static void applyJakselTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 12.0f; // Sangat melengkung / Modern Pill
        style.FrameRounding = 8.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.96f, 0.94f, 0.92f, 1.00f); // Cream hangat
        colors[ImGuiCol_Text]           = ImVec4(0.20f, 0.18f, 0.18f, 1.00f); // Dark Charcoal
        colors[ImGuiCol_Border]         = ImVec4(0.85f, 0.75f, 0.70f, 0.80f);
        colors[ImGuiCol_FrameBg]        = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.82f, 0.65f, 0.60f, 1.00f); // Muted Rose
        colors[ImGuiCol_ButtonHovered]  = ImVec4(0.90f, 0.72f, 0.68f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.75f, 0.58f, 0.52f, 1.00f);
        colors[ImGuiCol_CheckMark]      = ImVec4(0.60f, 0.40f, 0.35f, 1.00f);
    }

    // Tema 8: To The Moon (Crypto / Finance Candlestick)
    static void applyCryptoTheme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 6.0f;
        style.FrameRounding = 4.0f;

        ImVec4* colors = style.Colors;
        colors[ImGuiCol_WindowBg]       = ImVec4(0.07f, 0.09f, 0.12f, 1.00f); // Binance Dark
        colors[ImGuiCol_Text]           = ImVec4(0.93f, 0.94f, 0.96f, 1.00f);
        colors[ImGuiCol_Border]         = ImVec4(0.18f, 0.22f, 0.28f, 1.00f);
        colors[ImGuiCol_FrameBg]        = ImVec4(0.12f, 0.15f, 0.20f, 1.00f);
        colors[ImGuiCol_Button]         = ImVec4(0.05f, 0.65f, 0.40f, 1.00f); // Bull Green
        colors[ImGuiCol_ButtonHovered]  = ImVec4(0.08f, 0.80f, 0.50f, 1.00f);
        colors[ImGuiCol_ButtonActive]   = ImVec4(0.85f, 0.20f, 0.25f, 1.00f); // Bear Red
        colors[ImGuiCol_CheckMark]      = ImVec4(0.05f, 0.75f, 0.45f, 1.00f);
    }
};
