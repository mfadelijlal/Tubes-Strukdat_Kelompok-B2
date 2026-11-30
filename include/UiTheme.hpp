#pragma once

#include "imgui.h"

namespace UiColor {
inline constexpr ImU32 bgTop      = IM_COL32(27, 21, 64, 255);
inline constexpr ImU32 bgBottom   = IM_COL32(15, 12, 38, 255);
inline constexpr ImU32 paper      = IM_COL32(33, 29, 68, 255);
inline constexpr ImU32 paperDark  = IM_COL32(23, 19, 47, 255);
inline constexpr ImU32 searchBg   = IM_COL32(36, 32, 74, 255);
inline constexpr ImU32 line       = IM_COL32(64, 56, 108, 255);
inline constexpr ImU32 lineStrong = IM_COL32(81, 71, 138, 255);
inline constexpr ImU32 shadow     = IM_COL32(13, 10, 32, 255);
inline constexpr ImU32 pink       = IM_COL32(255, 63, 210, 255);
inline constexpr ImU32 pinkHover  = IM_COL32(229, 45, 189, 255);
inline constexpr ImU32 pinkShadow = IM_COL32(142, 38, 126, 255);
inline constexpr ImU32 green      = IM_COL32(56, 255, 179, 255);
inline constexpr ImU32 greenShadow= IM_COL32(22, 127, 104, 255);
inline constexpr ImU32 ink        = IM_COL32(247, 245, 255, 255);
inline constexpr ImU32 muted      = IM_COL32(170, 164, 202, 255);
inline constexpr ImU32 soft       = IM_COL32(222, 218, 247, 255);
inline constexpr ImU32 danger     = IM_COL32(255, 77, 113, 255);
inline constexpr ImU32 dangerSoft = IM_COL32(255, 154, 175, 255);
inline constexpr ImU32 yellow     = IM_COL32(255, 230, 109, 255);
inline constexpr ImU32 iconGray   = IM_COL32(170, 166, 150, 255);
inline constexpr ImU32 scanline   = IM_COL32(57, 255, 178, 13);
inline constexpr ImU32 overlayBg  = IM_COL32(5, 3, 17, 240);
inline constexpr ImU32 stageBg    = IM_COL32(16, 13, 37, 255);
inline constexpr ImU32 white      = IM_COL32(255, 255, 255, 255);
inline constexpr ImU32 black      = IM_COL32(0, 0, 0, 255);
inline constexpr ImU32 grayText   = IM_COL32(211, 211, 211, 255);
}

struct AppFonts {
    ImFont* body = nullptr;      // DM Sans regular (fallback DejaVu/Lato)
    ImFont* bodyBold = nullptr;  // DM Sans bold
    ImFont* serif = nullptr;     // Fraunces (fallback DejaVu Serif)
    ImFont* mono = nullptr;      // monospace untuk art & angka
};

extern AppFonts gFonts;

namespace UiTheme {
// Harus dipanggil setelah ImGui::CreateContext().
void init();
}
