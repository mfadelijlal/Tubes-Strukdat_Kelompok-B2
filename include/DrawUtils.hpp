#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "imgui.h"

#include "UiTheme.hpp"

// Helper gambar bersama antara WebUi dan class-class Easter Egg.
// Sebelumnya semua fungsi ini tinggal di anonymous namespace WebUi.cpp.

inline constexpr ImU32 kGlitchRed = IM_COL32(255, 23, 77, 255);
inline constexpr ImU32 kGlitchBlue = IM_COL32(22, 186, 255, 255);

inline float clampf(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}

inline int stepIndex(double elapsed, double interval, int count) {
    if (interval <= 0.0 || count <= 0)
        return 0;

    int index = static_cast<int>(std::floor(elapsed / interval)) % count;
    return index < 0 ? index + count : index;
}

inline float stepped(double elapsed, const float* values, int count, double interval) {
    return values[stepIndex(elapsed, interval, count)];
}

inline ImVec2 calcText(ImFont* font, float size, const std::string& text, float wrap = 0.0f) {
    return font->CalcTextSizeA(size, 1e30f, wrap, text.c_str());
}

inline void drawText(
    ImDrawList* draw,
    ImFont* font,
    float size,
    ImVec2 pos,
    ImU32 color,
    const std::string& text,
    float wrap = 0.0f
) {
    draw->AddText(font, size, pos, color, text.c_str(), nullptr, wrap);
}

inline void drawTextCentered(
    ImDrawList* draw,
    ImFont* font,
    float size,
    float centerX,
    float y,
    ImU32 color,
    const std::string& text
) {
    ImVec2 sizeText = calcText(font, size, text);
    drawText(draw, font, size, ImVec2(centerX - sizeText.x * 0.5f, y), color, text);
}

inline void drawTextSpaced(
    ImDrawList* draw,
    ImFont* font,
    float size,
    ImVec2 pos,
    ImU32 color,
    const std::string& text,
    float spacing
) {
    float x = pos.x;

    for (char c : text) {
        std::string glyph(1, c);
        drawText(draw, font, size, ImVec2(x, pos.y), color, glyph);
        x += calcText(font, size, glyph).x + spacing;
    }
}

inline void drawTextSpacedCentered(
    ImDrawList* draw,
    ImFont* font,
    float size,
    float centerX,
    float y,
    ImU32 color,
    const std::string& text,
    float spacing
) {
    float width = calcText(font, size, text).x;
    width += spacing * static_cast<float>(text.empty() ? 0 : text.size() - 1);
    drawTextSpaced(draw, font, size, ImVec2(centerX - width * 0.5f, y), color, text, spacing);
}

inline std::vector<std::string> wrapWords(
    ImFont* font,
    float size,
    const std::string& text,
    float maxWidth
) {
    std::vector<std::string> lines;
    std::string current;
    size_t index = 0;

    while (index < text.size()) {
        if (text[index] == '\n') {
            lines.push_back(current);
            current.clear();
            ++index;
            continue;
        }

        size_t space = text.find(' ', index);
        std::string word = text.substr(
            index,
            (space == std::string::npos ? text.size() : space) - index
        );

        std::string candidate = current.empty() ? word : current + " " + word;

        if (!current.empty() && calcText(font, size, candidate).x > maxWidth) {
            lines.push_back(current);
            current = word;
        }
        else {
            current = candidate;
        }

        if (space == std::string::npos)
            break;

        index = space + 1;
    }

    lines.push_back(current);
    return lines;
}

inline void drawMultilineCentered(
    ImDrawList* draw,
    ImFont* font,
    float size,
    float centerX,
    float y,
    ImU32 color,
    const std::string& text
) {
    std::string line;
    float lineHeight = calcText(font, size, "Ag").y;

    for (size_t i = 0; i <= text.size(); ++i) {
        if (i == text.size() || text[i] == '\n') {
            if (!line.empty()) {
                drawTextCentered(draw, font, size, centerX + 1.0f, y + 1.0f,
                    IM_COL32(255, 230, 109, 45), line);
                drawTextCentered(draw, font, size, centerX, y, color, line);
            }
            line.clear();
            y += lineHeight;
        }
        else {
            line.push_back(text[i]);
        }
    }
}

inline std::string formatRupiah(long long amount) {
    std::string digits = std::to_string(amount);
    std::string out;

    int count = 0;

    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i) {
        out.push_back(digits[static_cast<size_t>(i)]);
        ++count;

        if (count % 3 == 0 && i > 0)
            out.push_back('.');
    }

    std::reverse(out.begin(), out.end());
    return "Rp" + out;
}
